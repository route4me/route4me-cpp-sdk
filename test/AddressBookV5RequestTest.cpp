#include "CurlRequestCapture.h"

#include <cstdarg>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string_view>
#include <utility>
#include <curl/curl.h>
#include <route4me.h>

CapturedRequest capturedRequest;

namespace {
const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/address-book/addresses";
CapturedRequest pending;
std::string customMethod;
curl_write_callback bodyCallback = nullptr, headerCallback = nullptr;
void* bodyContext = nullptr;
void* headerContext = nullptr;
std::string responseBody = "{\"ok\":true}";
std::vector<std::string> responseHeaders;
long responseStatus = 200;
CURLcode transferResult = CURLE_OK;
bool failInfo = false, failHeader = false, rejectEscape = false;

bool detached()
{
    return !bodyCallback && !headerCallback && !bodyContext && !headerContext;
}

bool matches(const char* method, const std::string& path, const Json::Value& expectedBody = Json::Value(),
             const std::string& query = "api_key=key%26value")
{
    const std::vector<std::string> headers = {"Content-Type: application/json", "Accept: application/json"};
    if (capturedRequest.method != method || capturedRequest.url != endpoint + path + "?" + query ||
        capturedRequest.headers != headers || !detached())
        return false;
    if (expectedBody.isNull())
        return capturedRequest.payload.empty();
    Json::Value actual;
    std::istringstream input(capturedRequest.payload);
    std::string errors;
    return Json::parseFromStream(Json::CharReaderBuilder(), input, &actual, &errors) && actual == expectedBody;
}

Json::Value ids()
{
    Json::Value result(Json::arrayValue);
    result.append(Json::Int64(5000000000LL));
    result.append(Json::UInt64(18446744073709551615ULL));
    return result;
}

bool checkRequests(CRoute4Me& sdk)
{
    if (sdk.get_address_book_contact_v5("123 /?&+#%") != 0 ||
        !matches("GET", "/show", Json::Value(), "address_id=123%20%2F%3F%26%2B%23%25&api_key=key%26value"))
        return false;
    if (sdk.get_address_book_contact_v5("5000000000") != 0 ||
        !matches("GET", "/show", Json::Value(), "address_id=5000000000&api_key=key%26value"))
        return false;
    Json::Value changes(Json::objectValue);
    changes["address_alias"] = "Depot \"West\"";
    changes["member_id"] = Json::Int64(5000000000LL);
    changes["extension"]["enabled"] = false;
    changes["extension"]["nullable"] = Json::Value();
    const auto original = changes;
    for (const auto& pair : {std::pair{"123 /?&+#%", "/123%20%2F%3F%26%2B%23%25"},
                             std::pair{".", "/%2E"}, std::pair{"..", "/%2E%2E"}}) {
        if (sdk.update_address_book_contact_v5(pair.first, changes) != 0 || changes != original ||
            !matches("PUT", pair.second, original))
            return false;
    }
    const auto selected = ids();
    const auto originalIds = selected;
    Json::Value expected(Json::objectValue);
    expected["address_ids"] = selected;
    if (sdk.get_address_book_contacts_by_ids_v5(selected) != 0 || selected != originalIds ||
        !matches("POST", "/show", expected))
        return false;
    if (sdk.remove_address_book_contacts_by_ids_v5(selected) != 0 || selected != originalIds ||
        !matches("DELETE", "/delete", expected) || sdk.get_json_resp()["data"]["ok"] != true)
        return false;
    Json::Value filter(Json::objectValue);
    filter["query"] = "Depot";
    filter["bounding_box"] = Json::Value();
    filter["selected_areas"][0]["type"] = "circle";
    filter["selected_areas"][0]["value"]["center"]["lat"] = -33.9;
    filter["selected_areas"][0]["value"]["center"]["lng"] = 151.2;
    filter["selected_areas"][0]["value"]["distance"] = 1000;
    filter["extension"] = false;
    const auto originalFilter = filter;
    expected = Json::Value(Json::objectValue);
    expected["filter"] = filter;
    return sdk.remove_address_book_contacts_by_areas_v5(filter) == 0 && filter == originalFilter &&
           matches("DELETE", "/delete-by-areas", expected);
}

bool checkJobs(CRoute4Me& sdk)
{
    responseStatus = 202;
    responseBody.clear();
    responseHeaders = {"HTTP/1.1 100 Continue\r\n", "Location: stale\r\n", "X-Job-Id: stale\r\n",
                       "HTTP/2 202\r\n", "LoCaTiOn: /jobs/status/abc\r\n", "X-JOB-ID:\tjob-1 \t\r\n", "\r\n"};
    if (sdk.remove_address_book_contacts_by_ids_v5(ids()) != 0 || !detached() || !sdk.get_raw_resp().empty() ||
        sdk.get_json_resp()["status"] != 202 || sdk.get_json_resp()["jobId"] != "job-1" ||
        sdk.get_json_resp()["location"] != "/jobs/status/abc" || !sdk.get_json_resp()["data"].isNull())
        return false;
    responseHeaders = {"HTTP/2 202\r\n", "\r\n"};
    Json::Value filter(Json::objectValue);
    filter["query"] = "Depot";
    if (sdk.remove_address_book_contacts_by_areas_v5(filter) != 0 ||
        sdk.get_json_resp()["jobId"] != "" || sdk.get_json_resp()["location"] != "" || !detached())
        return false;
    responseStatus = 200;
    responseBody = "{\"deleted\":true}";
    responseHeaders = {"HTTP/2 200\r\n", "\r\n"};
    if (sdk.remove_address_book_contacts_by_ids_v5(ids()) != 0 || sdk.get_raw_resp() != responseBody ||
        sdk.get_json_resp()["data"]["deleted"] != true || sdk.get_json_resp()["status"] != 200)
        return false;
    responseHeaders.clear();
    responseBody = "{\"address_id\":42}";
    if (sdk.get_address_book_contact_v5("42") != 0 || sdk.get_json_resp().isMember("jobId") ||
        sdk.get_json_resp()["address_id"] != 42 || !detached())
        return false;
    // Legacy requests retain their original empty-response behavior and headers.
    responseStatus = 202;
    responseBody.clear();
    if (sdk.remove_address_book_contacts("42") != CRoute4Me::ERR_CURL_EMPTY || !detached() ||
        !capturedRequest.headers.empty())
        return false;
    responseStatus = 200;
    responseBody = "{\"ok\":true}";
    if (sdk.get_address_book_contacts_by_text("Depot") != 0 || !detached() ||
        capturedRequest.url != std::string(CRoute4Me::R4_ADDRESS_BOOK) +
            "?api_key=key%26value&limit=10&offset=0&query=Depot" || !capturedRequest.headers.empty())
        return false;
    Json::Value page(Json::objectValue);
    page["offset"] = 20;
    page["limit"] = 5;
    page["query"] = "Depot";
    const auto original = page;
    return sdk.search_address_book_contacts(page) == 0 && page == original && detached() &&
           capturedRequest.url == std::string(CRoute4Me::R4_ADDRESS_BOOK) +
               "?api_key=key%26value&limit=5&offset=20&query=Depot" && capturedRequest.payload.empty() &&
           capturedRequest.headers == std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"};
}

bool checkErrors(CRoute4Me& sdk)
{
    const auto selected = ids();
    for (long status : {404L, 406L, 500L}) {
        responseStatus = status;
        responseBody = status == 404 ? "" : "{\"message\":\"rejected\"}";
        if (sdk.remove_address_book_contacts_by_ids_v5(selected) != CRoute4Me::ERR_HTTP ||
            sdk.get_raw_resp() != responseBody || !sdk.get_json_resp().isNull() || !detached())
            return false;
    }
    responseStatus = 403;
    responseBody = "{\"message\":\"forbidden\"}";
    Json::Value filter(Json::objectValue);
    filter["selected_areas"] = Json::Value(Json::arrayValue);
    if (sdk.remove_address_book_contacts_by_areas_v5(filter) != CRoute4Me::ERR_HTTP ||
        sdk.get_raw_resp() != responseBody || !sdk.get_json_resp().isNull() || !detached())
        return false;
    responseStatus = 200;
    for (const auto& test : {std::pair{"", CRoute4Me::ERR_CURL_EMPTY},
                             std::pair{"invalid JSON", CRoute4Me::ERR_JSON},
                             std::pair{"{} trailing", CRoute4Me::ERR_JSON},
                             std::pair{"{\"errors\":[\"rejected\"]}", CRoute4Me::ERR_API}}) {
        responseBody = test.first;
        if (sdk.remove_address_book_contacts_by_ids_v5(selected) != test.second || !detached())
            return false;
    }
    responseBody = "{\"ok\":true}";
    transferResult = CURLE_COULDNT_CONNECT;
    const int failedTransfer = sdk.remove_address_book_contacts_by_ids_v5(selected);
    transferResult = CURLE_OK;
    failInfo = true;
    const int failedInfo = sdk.remove_address_book_contacts_by_ids_v5(selected);
    failInfo = false;
    failHeader = true;
    const int failedHeader = sdk.remove_address_book_contacts_by_ids_v5(selected);
    failHeader = false;
    return failedTransfer == CRoute4Me::ERR_CURL_RESP && failedInfo == CRoute4Me::ERR_CURL_RESP &&
        failedHeader == CRoute4Me::ERR_CURL_RESP && detached() &&
        sdk.remove_address_book_contacts_by_ids_v5(selected) == 0;
}

template<class Call>
bool rejects(Call call, int expected)
{
    capturedRequest = {};
    return call() == expected && capturedRequest.url.empty() && detached();
}

bool checkValidation(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    for (const char* id : {static_cast<const char*>(nullptr), ""}) {
        if (!rejects([&] { return sdk.get_address_book_contact_v5(id); }, CRoute4Me::ERR_PARAM) ||
            !rejects([&] { return sdk.update_address_book_contact_v5(id, object); }, CRoute4Me::ERR_PARAM))
            return false;
    }
    for (const auto& invalid : {Json::Value(), Json::Value("text"), Json::Value(Json::arrayValue)}) {
        if (!rejects([&] { return sdk.update_address_book_contact_v5("42", invalid); }, CRoute4Me::ERR_PARAM_TP) ||
            !rejects([&] { return sdk.remove_address_book_contacts_by_areas_v5(invalid); }, CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    for (const auto& invalid : {Json::Value(), object, Json::Value("42")}) {
        if (!rejects([&] { return sdk.get_address_book_contacts_by_ids_v5(invalid); }, CRoute4Me::ERR_PARAM_TP) ||
            !rejects([&] { return sdk.remove_address_book_contacts_by_ids_v5(invalid); }, CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    for (const auto& value : {Json::Value(), Json::Value(true), Json::Value("42"), Json::Value(1.5), object}) {
        Json::Value invalid(Json::arrayValue);
        invalid.append(value);
        if (!rejects([&] { return sdk.get_address_book_contacts_by_ids_v5(invalid); }, CRoute4Me::ERR_PARAM_TP) ||
            !rejects([&] { return sdk.remove_address_book_contacts_by_ids_v5(invalid); }, CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    const Json::Value empty(Json::arrayValue);
    if (!rejects([&] { return sdk.get_address_book_contacts_by_ids_v5(empty); }, CRoute4Me::ERR_PARAM) ||
        !rejects([&] { return sdk.remove_address_book_contacts_by_ids_v5(empty); }, CRoute4Me::ERR_PARAM))
        return false;
    rejectEscape = true;
    const bool escaped = rejects([&] { return sdk.update_address_book_contact_v5("escape-failure", object); }, CRoute4Me::ERR_CURL);
    rejectEscape = false;
    return escaped && sdk.get_address_book_contact_v5("42") == 0;
}
} // namespace

extern "C" void __real_curl_easy_reset(CURL*);
extern "C" void __wrap_curl_easy_reset(CURL* handle)
{
    pending = {};
    customMethod.clear();
    bodyCallback = headerCallback = nullptr;
    bodyContext = headerContext = nullptr;
    __real_curl_easy_reset(handle);
}

extern "C" CURLcode __wrap_curl_easy_setopt(CURL*, CURLoption option, ...)
{
    if (failHeader && option == CURLOPT_HEADERDATA)
        return CURLE_BAD_FUNCTION_ARGUMENT;
    va_list args;
    va_start(args, option);
    if (option == CURLOPT_URL)
        pending.url = va_arg(args, const char*);
    else if (option == CURLOPT_CUSTOMREQUEST)
        customMethod = va_arg(args, const char*);
    else if (option == CURLOPT_HTTPGET && va_arg(args, long))
        pending.method = "GET";
    else if (option == CURLOPT_POSTFIELDS) {
        pending.payload = va_arg(args, const char*);
        pending.method = "POST";
    } else if (option == CURLOPT_WRITEFUNCTION)
        bodyCallback = va_arg(args, curl_write_callback);
    else if (option == CURLOPT_WRITEDATA)
        bodyContext = va_arg(args, void*);
    else if (option == CURLOPT_HEADERFUNCTION)
        headerCallback = va_arg(args, curl_write_callback);
    else if (option == CURLOPT_HEADERDATA)
        headerContext = va_arg(args, void*);
    else if (option == CURLOPT_HTTPHEADER) {
        for (auto* h = va_arg(args, curl_slist*); h; h = h->next)
            pending.headers.emplace_back(h->data);
    }
    va_end(args);
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_perform(CURL*)
{
    capturedRequest = pending;
    if (!customMethod.empty())
        capturedRequest.method = customMethod;
    if (transferResult != CURLE_OK)
        return transferResult;
    for (auto line : responseHeaders) {
        if (headerCallback && headerCallback(line.data(), 1, line.size(), headerContext) != line.size())
            return CURLE_WRITE_ERROR;
    }
    if (!responseBody.empty() && bodyCallback &&
        bodyCallback(responseBody.data(), 1, responseBody.size(), bodyContext) != responseBody.size())
        return CURLE_WRITE_ERROR;
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_getinfo(CURL*, CURLINFO option, ...)
{
    if (failInfo)
        return CURLE_BAD_FUNCTION_ARGUMENT;
    va_list args;
    va_start(args, option);
    if (option == CURLINFO_RESPONSE_CODE)
        *va_arg(args, long*) = responseStatus;
    va_end(args);
    return CURLE_OK;
}

extern "C" char* __real_curl_easy_escape(CURL*, const char*, int);
extern "C" char* __wrap_curl_easy_escape(CURL* handle, const char* text, int length)
{
    const size_t size = length == 0 ? std::strlen(text) : static_cast<size_t>(length);
    if (rejectEscape && std::string_view(text, size) == "escape-failure")
        return nullptr;
    return __real_curl_easy_escape(handle, text, length);
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = checkRequests(sdk) && checkJobs(sdk) && checkErrors(sdk) && checkValidation(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "V5 address-book request, job response or isolation check failed\n";
    return passed ? 0 : 1;
}
