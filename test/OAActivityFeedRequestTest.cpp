#include "CurlRequestCapture.h"

#include <cstdarg>
#include <iostream>
#include <string_view>
#include <utility>
#include <curl/curl.h>
#include <route4me.h>

namespace {
CapturedRequest pending, captured;
curl_write_callback receiver = nullptr;
void* receiverData = nullptr;
std::string response = "{\"data\":[],\"metadata\":{\"total\":0}}";
long status = 200;
CURLcode transferResult = CURLE_OK;
bool failInfo = false, failSetopt = false, rejectEscape = false, headerCallbackInstalled = false;
unsigned transfers = 0;
const std::string root = "https://oa.route4me.com/api/v1/feed/";

bool detached() { return !receiver && !receiverData; }

bool matches(const std::string& path, const std::string& query = "api_key=key%26value")
{
    return captured.method == "GET" && captured.url == root + path + "?" + query &&
        captured.payload.empty() && captured.headers ==
            std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} &&
        detached() && !headerCallbackInstalled;
}

bool checkRequests(CRoute4Me& sdk)
{
    for (const auto& item : {std::pair{"event /?&+#%", "event/event%20%2F%3F%26%2B%23%25"},
                             std::pair{".", "event/%2E"}, std::pair{"..", "event/%2E%2E"},
                             std::pair{"caf\xc3\xa9", "event/caf%C3%A9"}}) {
        response = "{\"data\":{\"event_id\":\"sample\",\"extension\":null},\"metadata\":{\"count\":1}}";
        const unsigned before = transfers;
        if (sdk.get_oa_activity_event(item.first) != 0 || transfers != before + 1 ||
            !matches(item.second) || sdk.get_raw_resp() != response ||
            sdk.get_json_resp()["data"]["event_id"] != "sample" ||
            !sdk.get_json_resp()["data"]["extension"].isNull() || sdk.get_json_resp()["metadata"]["count"] != 1)
            return false;
    }
    response = "{\"data\":[{\"event_id\":\"first\"},{\"event_id\":\"second\"}],\"metadata\":{\"total\":99}}";
    unsigned before = transfers;
    if (sdk.get_oa_activity_feed() != 0 || transfers != before + 1 || !matches("all") ||
        sdk.get_json_resp()["data"].size() != 2 || sdk.get_json_resp()["metadata"]["total"] != 99)
        return false;
    Json::Value filters(Json::objectValue);
    filters["api_key"] = Json::Value(Json::arrayValue);
    filters["from_ts"] = Json::Int64(-5000000000LL);
    filters["trim_ts"] = Json::UInt64(18446744073709551615ULL);
    filters["offset"] = Json::UInt64(5000000000ULL);
    filters["limit"] = 25;
    filters["type"] = "report.weekly /&+?";
    filters["hidden"] = true;
    const auto original = filters;
    for (int attempt = 0; attempt < 2; ++attempt) {
        before = transfers;
        if (sdk.get_oa_activity_feed(filters) != 0 || filters != original || transfers != before + 1 ||
            !matches("all", "api_key=key%26value&from_ts=-5000000000&hidden=true&limit=25&offset=5000000000"
                            "&trim_ts=18446744073709551615&type=report.weekly%20%2F%26%2B%3F"))
            return false;
    }
    filters = Json::Value(Json::objectValue);
    filters["hidden"] = false;
    filters["offset"] = 0;
    filters["limit"] = 0;
    response = "{\"data\":[],\"metadata\":{}}";
    return sdk.get_oa_activity_feed(filters) == 0 &&
        matches("all", "api_key=key%26value&hidden=false&limit=0&offset=0") && sdk.get_json_resp()["data"].empty();
}

template<class Call>
bool rejects(Call call, CRoute4Me& sdk, int code)
{
    const auto before = transfers;
    return call() == code && sdk.get_err_code() == code && !sdk.get_err_msg().empty() && transfers == before;
}

bool checkValidation(CRoute4Me& sdk)
{
    for (const char* id : {static_cast<const char*>(nullptr), ""})
        if (!rejects([&] { return sdk.get_oa_activity_event(id); }, sdk, CRoute4Me::ERR_PARAM))
            return false;
    rejectEscape = true;
    const bool escapeRejected = rejects([&] { return sdk.get_oa_activity_event("escape-failure"); }, sdk, CRoute4Me::ERR_CURL);
    rejectEscape = false;
    if (!escapeRejected)
        return false;
    for (const auto& value : {Json::Value(), Json::Value("text"), Json::Value(Json::arrayValue)})
        if (!rejects([&] { return sdk.get_oa_activity_feed(value); }, sdk, CRoute4Me::ERR_SYNTAX))
            return false;
    for (const char* name : {"from_ts", "trim_ts", "offset", "limit"}) {
        for (const auto& value : {Json::Value(), Json::Value("1"), Json::Value(true), Json::Value(1.5),
                                  Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
            Json::Value filters(Json::objectValue);
            filters[name] = value;
            const auto original = filters;
            if (!rejects([&] { return sdk.get_oa_activity_feed(filters); }, sdk, CRoute4Me::ERR_PARAM_TP) || filters != original)
                return false;
        }
    }
    for (const char* name : {"offset", "limit"}) {
        Json::Value filters(Json::objectValue);
        filters[name] = -1;
        if (!rejects([&] { return sdk.get_oa_activity_feed(filters); }, sdk, CRoute4Me::ERR_PARAM))
            return false;
    }
    for (const char* name : {"hidden", "type"}) {
        Json::Value filters(Json::objectValue);
        filters[name] = 1;
        if (!rejects([&] { return sdk.get_oa_activity_feed(filters); }, sdk, CRoute4Me::ERR_PARAM_TP))
            return false;
        filters[name] = Json::Value();
        if (!rejects([&] { return sdk.get_oa_activity_feed(filters); }, sdk, CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    // Visibility writes and alternate authentication are not read filters.
    for (const char* name : {"hide", "auth_token", "extension"}) {
        Json::Value filters(Json::objectValue);
        filters[name] = "value";
        if (!rejects([&] { return sdk.get_oa_activity_feed(filters); }, sdk, CRoute4Me::ERR_PARAM))
            return false;
    }
    return sdk.get_oa_activity_feed() == 0 && matches("all");
}

bool checkErrors(CRoute4Me& sdk)
{
    for (bool event : {false, true}) {
        auto call = [&] { return event ? sdk.get_oa_activity_event("sample") : sdk.get_oa_activity_feed(); };
        for (long failure : {302L, 403L, 404L, 500L}) {
            status = failure;
            response = "{\"data\":[{\"event_id\":\"not-a-success\"}]}";
            if (call() != CRoute4Me::ERR_HTTP || sdk.get_raw_resp() != response || !sdk.get_json_resp().isNull() || !detached())
                return false;
        }
        status = 200;
        for (const char* invalid : {"not JSON", "{} trailing", "{\"data\":[],\"data\":[1]}", "{/*comment*/}"}) {
            response = invalid;
            if (call() != CRoute4Me::ERR_JSON || !sdk.get_json_resp().isNull() || !detached())
                return false;
        }
        response.clear();
        for (long emptyStatus : {200L, 202L, 204L}) {
            status = emptyStatus;
            if (call() != CRoute4Me::ERR_CURL_EMPTY || !sdk.get_json_resp().isNull())
                return false;
        }
        status = 200;
        response = "{\"errors\":[\"denied\"]}";
        if (call() != CRoute4Me::ERR_API || sdk.get_json_resp()["errors"][0] != "denied")
            return false;
        response = "{\"data\":[],\"metadata\":{}}";
        transferResult = CURLE_RECV_ERROR;
        const bool transferFailed = call() == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull() && detached();
        transferResult = CURLE_OK;
        failInfo = true;
        const bool infoFailed = call() == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull() && detached();
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        const bool setupFailed = call() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached();
        failSetopt = false;
        if (!transferFailed || !infoFailed || !setupFailed || call() != 0 || !detached())
            return false;
    }
    // Existing methods retain their response behavior and endpoints after strict reads.
    status = 503;
    response = "{\"legacy\":true}";
    if (sdk.get_all_activities() != 0 || sdk.get_json_resp()["legacy"] != true ||
        captured.url != "https://www.route4me.com/api/get_activities.php?api_key=key%26value&limit=0&offset=10" ||
        !captured.headers.empty() || !detached())
        return false;
    if (sdk.get_activity_feed() != 0 || sdk.get_json_resp()["legacy"] != true ||
        captured.url != "https://www.route4me.com/api.v4/activity_feed.php?api_key=key%26value")
        return false;
    status = 200;
    response = "{\"data\":[],\"metadata\":{}}";
    return sdk.get_oa_activity_feed() == 0 && matches("all");
}
}

extern "C" void __real_curl_easy_reset(CURL*);
extern "C" void __wrap_curl_easy_reset(CURL* handle)
{
    pending = {};
    receiver = nullptr;
    receiverData = nullptr;
    __real_curl_easy_reset(handle);
}

extern "C" CURLcode __wrap_curl_easy_setopt(CURL*, CURLoption option, ...)
{
    if (failSetopt && option == CURLOPT_URL)
        return CURLE_OUT_OF_MEMORY;
    va_list args;
    va_start(args, option);
    if (option == CURLOPT_URL)
        pending.url = va_arg(args, const char*);
    else if (option == CURLOPT_CUSTOMREQUEST)
        pending.method = va_arg(args, const char*);
    else if (option == CURLOPT_HTTPGET && va_arg(args, long))
        pending.method = "GET";
    else if (option == CURLOPT_POST && va_arg(args, long))
        pending.method = "POST";
    else if (option == CURLOPT_POSTFIELDS) {
        pending.payload = va_arg(args, const char*);
        pending.method = "POST";
    } else if (option == CURLOPT_WRITEFUNCTION)
        receiver = va_arg(args, curl_write_callback);
    else if (option == CURLOPT_WRITEDATA)
        receiverData = va_arg(args, void*);
    else if (option == CURLOPT_HEADERFUNCTION)
        headerCallbackInstalled = true;
    else if (option == CURLOPT_HTTPHEADER) {
        pending.headers.clear();
        for (auto* header = va_arg(args, curl_slist*); header; header = header->next)
            pending.headers.emplace_back(header->data);
    }
    va_end(args);
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_perform(CURL*)
{
    ++transfers;
    captured = pending;
    if (transferResult != CURLE_OK)
        return transferResult;
    if (!receiver || !receiverData)
        return CURLE_FAILED_INIT;
    if (!response.empty() && receiver(response.data(), 1, response.size(), receiverData) != response.size())
        return CURLE_WRITE_ERROR;
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_getinfo(CURL*, CURLINFO info, ...)
{
    if (failInfo || info != CURLINFO_RESPONSE_CODE)
        return CURLE_BAD_FUNCTION_ARGUMENT;
    va_list args;
    va_start(args, info);
    *va_arg(args, long*) = status;
    va_end(args);
    return CURLE_OK;
}

extern "C" char* __real_curl_easy_escape(CURL*, const char*, int);
extern "C" char* __wrap_curl_easy_escape(CURL* handle, const char* text, int length)
{
    if (rejectEscape && std::string_view(text, length) == "escape-failure")
        return nullptr;
    return __real_curl_easy_escape(handle, text, length);
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = checkRequests(sdk) && checkValidation(sdk) && checkErrors(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "OA activity feed request, response or compatibility check failed\n";
    return passed ? 0 : 1;
}
