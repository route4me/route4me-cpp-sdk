#include "CurlRequestCapture.h"

#include <cstdarg>
#include <iostream>
#include <sstream>
#include <string_view>
#include <curl/curl.h>
#include <route4me.h>

namespace {
CapturedRequest pending, captured;
std::string customMethod;
curl_write_callback receiver = nullptr;
void* receiverData = nullptr;
std::string response = "{\"status\":true,\"extension\":null}";
long status = 200;
CURLcode transferResult = CURLE_OK;
bool failInfo = false, failSetopt = false;
unsigned transfers = 0;
const std::string endpoint = "https://api.route4me.com/api.v4/order_custom_user_fields.php";

bool detached() { return !receiver && !receiverData; }

bool matches(const std::string& method, const Json::Value& body = Json::Value())
{
    if (captured.method != method || captured.url != endpoint + "?api_key=key%26value" ||
        captured.headers != std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} ||
        !detached())
        return false;
    if (body.isNull())
        return captured.payload.empty();
    Json::Value decoded;
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::istringstream input(captured.payload);
    std::string errors;
    return Json::parseFromStream(reader, input, &decoded, &errors) && decoded == body;
}

bool checkRequests(CRoute4Me& sdk)
{
    response = "[{\"order_custom_field_id\":5000000000,\"order_custom_field_name\":\"sample\"}]";
    auto before = transfers;
    if (sdk.get_order_custom_user_fields() != 0 || transfers != before + 1 || !matches("GET") ||
        sdk.get_raw_resp() != response || sdk.get_json_resp()[0]["order_custom_field_id"].asInt64() != 5000000000LL)
        return false;

    Json::Value data(Json::objectValue);
    data["order_custom_field_name"] = "field /&+?";
    data["order_custom_field_label"] = "Caf\xc3\xa9";
    data["order_custom_field_type"] = "dropdown";
    data["order_custom_field_type_info"]["short_label"] = "Choice";
    data["order_custom_field_type_info"]["allowed_values"].append("first");
    data["order_custom_field_type_info"]["allowed_values"].append("first");
    data["order_custom_field_type_info"]["allowed_values"].append("last");
    data["extension"]["nested"] = Json::Value();
    data["extension"]["enabled"] = false;
    data["extension"]["empty"] = "";
    data["extension"]["wide"] = Json::Int64(5000000000LL);
    // A body field must not override constructor authentication or enter the query.
    data["api_key"] = "body-only";
    const Json::Value original = data;
    response = "{\"status\":true,\"extension\":null}";
    for (int repeat = 0; repeat < 2; ++repeat) {
        before = transfers;
        if (sdk.create_order_custom_user_field(data) != 0 || transfers != before + 1 ||
            data != original || !matches("POST", original) || sdk.get_json_resp()["status"] != true ||
            !sdk.get_json_resp().isMember("extension"))
            return false;
    }

    Json::Value update(Json::objectValue);
    update["order_custom_field_id"] = Json::Int64(5000000000LL);
    update["order_custom_field_label"] = "Renamed";
    update["order_custom_field_type_info"]["short_label"] = "";
    update["extension"] = Json::Value();
    const Json::Value originalUpdate = update;
    before = transfers;
    if (sdk.update_order_custom_user_field(update) != 0 || transfers != before + 1 ||
        update != originalUpdate || !matches("PUT", originalUpdate))
        return false;

    for (Json::Int64 id : {Json::Int64(1), Json::Int64(5000000000LL), Json::Int64(9223372036854775807LL)}) {
        Json::Value deletion(Json::objectValue);
        deletion["order_custom_field_id"] = id;
        before = transfers;
        if (sdk.delete_order_custom_user_field(id) != 0 || transfers != before + 1 || !matches("DELETE", deletion))
            return false;
    }
    // Reusing the client must remove the DELETE body and custom verb.
    response = "[]";
    return sdk.get_order_custom_user_fields() == 0 && matches("GET") && sdk.get_json_resp().isArray();
}

bool checkValidation(CRoute4Me& sdk)
{
    for (const auto& invalid : {Json::Value(), Json::Value("text"), Json::Value(true),
                                Json::Value(1), Json::Value(Json::arrayValue)}) {
        const auto original = invalid;
        const auto before = transfers;
        if (sdk.create_order_custom_user_field(invalid) != CRoute4Me::ERR_PARAM_TP ||
            sdk.update_order_custom_user_field(invalid) != CRoute4Me::ERR_PARAM_TP ||
            sdk.get_err_code() != CRoute4Me::ERR_PARAM_TP || sdk.get_err_msg().empty() ||
            transfers != before || invalid != original)
            return false;
    }
    for (Json::Int64 id : {Json::Int64(0), Json::Int64(-1)}) {
        const auto before = transfers;
        if (sdk.delete_order_custom_user_field(id) != CRoute4Me::ERR_PARAM ||
            sdk.get_err_code() != CRoute4Me::ERR_PARAM || sdk.get_err_msg().empty() || transfers != before)
            return false;
    }
    CRoute4Me escapeFailure("escape-failure");
    const auto before = transfers;
    return escapeFailure.get_order_custom_user_fields() == CRoute4Me::ERR_CURL && transfers == before && detached();
}

bool checkErrorsAndReuse(CRoute4Me& sdk)
{
    Json::Value data(Json::objectValue);
    data["order_custom_field_id"] = 1;
    for (int operation = 0; operation < 4; ++operation) {
        auto call = [&] {
            if (operation == 0) return sdk.get_order_custom_user_fields();
            if (operation == 1) return sdk.create_order_custom_user_field(data);
            if (operation == 2) return sdk.update_order_custom_user_field(data);
            return sdk.delete_order_custom_user_field(1);
        };
        for (long failure : {302L, 403L, 500L}) {
            status = failure;
            response = "{\"status\":true}";
            const int result = call();
            if (result != CRoute4Me::ERR_HTTP || !sdk.get_json_resp().isNull() || !detached()) {
                std::cerr << "HTTP failure case: operation=" << operation << " status=" << failure
                          << " SDK error=" << result << " detached=" << detached() << '\n';
                return false;
            }
        }
        status = 200;
        for (const char* invalid : {"not JSON", "{} trailing", "{\"status\":true,\"status\":false}"}) {
            response = invalid;
            if (call() != CRoute4Me::ERR_JSON || !sdk.get_json_resp().isNull() || !detached())
                return false;
        }
        response.clear();
        if (call() != CRoute4Me::ERR_CURL_EMPTY || !sdk.get_json_resp().isNull())
            return false;
        response = "{\"errors\":[\"denied\"]}";
        if (call() != CRoute4Me::ERR_API || sdk.get_json_resp()["errors"][0] != "denied")
            return false;
        response = "{\"status\":true}";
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
    // Legacy order reads retain their endpoint, header behavior and response semantics.
    status = 503;
    response = "{\"legacy\":true}";
    if (sdk.get_order("order /&1") != 0 || sdk.get_json_resp()["legacy"] != true ||
        captured.url != "https://www.route4me.com/api.v4/order.php?api_key=key%26value&order_id=order%20%2F%261" ||
        captured.method != "GET" || !captured.payload.empty() || !captured.headers.empty() || !detached())
        return false;
    status = 200;
    response = "[]";
    return sdk.get_order_custom_user_fields() == 0 && matches("GET");
}
}

extern "C" void __real_curl_easy_reset(CURL*);
extern "C" void __wrap_curl_easy_reset(CURL* handle)
{
    pending = {};
    customMethod.clear();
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
        customMethod = va_arg(args, const char*);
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
    else if (option == CURLOPT_HTTPHEADER) {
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
    if (!customMethod.empty())
        captured.method = customMethod;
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
    if (failInfo || (info != CURLINFO_RESPONSE_CODE && info != CURLINFO_REDIRECT_URL))
        return CURLE_BAD_FUNCTION_ARGUMENT;
    va_list args;
    va_start(args, info);
    if (info == CURLINFO_RESPONSE_CODE)
        *va_arg(args, long*) = status;
    else
        *va_arg(args, char**) = nullptr; // This fixture supplies no Location header.
    va_end(args);
    return CURLE_OK;
}

extern "C" char* __real_curl_easy_escape(CURL*, const char*, int);
extern "C" char* __wrap_curl_easy_escape(CURL* handle, const char* text, int length)
{
    if (std::string_view(text, length) == "escape-failure")
        return nullptr;
    return __real_curl_easy_escape(handle, text, length);
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = checkRequests(sdk);
        if (!passed)
            std::cerr << "Successful request contract checks failed\n";
        if (passed) {
            passed = checkValidation(sdk);
            if (!passed)
                std::cerr << "Argument validation checks failed\n";
        }
        if (passed) {
            passed = checkErrorsAndReuse(sdk);
            if (!passed)
                std::cerr << "Response error or client reuse checks failed\n";
        }
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Order custom field request, response or compatibility check failed\n";
    return passed ? 0 : 1;
}
