#include "OptimizationRouteId.h"

#include <algorithm>
#include <cstdarg>
#include <cstring>
#include <iostream>
#include <sstream>
#include <vector>
#include <curl/curl.h>

namespace {
struct Request {
    std::string method = "GET", url, body;
    std::vector<std::string> headers;
};
Request pending, captured;
std::string customMethod, response = "{\"ok\":true}";
curl_write_callback receiver = nullptr;
void* receiverData = nullptr;
unsigned transfers = 0;
CURLcode transferResult = CURLE_OK;
long responseStatus = 200;
bool rejectEscape = false;
const std::string endpoint = "https://www.route4me.com/api.v4/optimization_problem.php";
const std::vector<std::string> jsonHeaders = {"Content-Type: application/json", "Accept: application/json"};

void prepare(const std::string& body = "{\"ok\":true}")
{
    captured = {};
    response = body;
    transfers = 0;
    transferResult = CURLE_OK;
    responseStatus = 200;
    rejectEscape = false;
}

bool matches(const char* method, const std::string& url, const Json::Value& body, bool json = true)
{
    if (transfers != 1 || captured.method != method || captured.url != url ||
        captured.headers != (json ? jsonHeaders : std::vector<std::string>{}) || receiver || receiverData)
        return false;
    if (body.isNull())
        return captured.body.empty();
    Json::Value parsed;
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    std::istringstream input(captured.body);
    return Json::parseFromStream(reader, input, &parsed, &errors) && parsed == body;
}

bool checkUpdates(CRoute4Me& sdk)
{
    Json::Value body(Json::objectValue);
    body["parameters"]["route_name"] = "caf\xC3\xA9 route";
    body["parameters"]["route_time"] = 0;
    body["parameters"]["disable_optimization"] = false;
    body["parameters"]["custom_fields"]["optional"] = Json::Value();
    Json::Value options(Json::objectValue);
    options["reoptimize"] = true;
    options["redirect"] = 0;
    options["device_type"] = "web";
    options["api_key"] = "ignored";
    options["optimization_problem_id"] = "ignored";
    options["extra/name"] = "caf\xC3\xA9 + &";
    options["scientific"] = 1e20;
    const auto original = body;
    const auto originalOptions = options;
    prepare();
    if (sdk.update_optimization("opt/1 &", body, options) != 0 || body != original || options != originalOptions ||
        !matches("PUT", endpoint + "?api_key=key%26value&device_type=web&extra%2Fname=caf%C3%A9%20%2B%20%26"
                 "&optimization_problem_id=opt%2F1%20%26&redirect=0&reoptimize=1&scientific=1e%2B20", body))
        return false;

    // The same update operation links order-bearing addresses without changing
    // their order, repeated entries, full-width IDs or nested null values.
    body["addresses"] = Json::Value(Json::arrayValue);
    Json::Value address(Json::objectValue);
    address["order_id"] = Json::UInt64(18446744073709551615ULL);
    address["address"] = "Fixture stop";
    address["lat"] = 40.0;
    address["lng"] = -74.0;
    address["custom_fields"]["empty"] = Json::Value();
    body["addresses"].append(address);
    body["addresses"].append(address);
    const auto orders = body;
    options = Json::Value(Json::objectValue);
    options["redirect"] = false;
    prepare();
    if (sdk.update_optimization("opt", body, options) != 0 || body != orders ||
        !matches("PUT", endpoint + "?api_key=key%26value&optimization_problem_id=opt&redirect=0", orders))
        return false;

    // A destination update uses the same PUT, with its ID in the query and
    // address properties at the top level of the JSON body.
    body = Json::Value(Json::objectValue);
    body["first_name"] = "Updated";
    body["last_name"] = "";
    body["custom_fields"]["removed"] = Json::Value();
    options = Json::Value(Json::objectValue);
    options["route_destination_id"] = Json::UInt64(18446744073709551615ULL);
    const auto destinationOptions = options;
    prepare();
    if (sdk.update_optimization("opt", body, options) != 0 || options != destinationOptions ||
        !matches("PUT", endpoint + "?api_key=key%26value&optimization_problem_id=opt"
                 "&route_destination_id=18446744073709551615", body))
        return false;
    prepare();
    return sdk.update_optimization("opt", Json::Value(Json::objectValue)) == 0 &&
        matches("PUT", endpoint + "?api_key=key%26value&optimization_problem_id=opt", Json::Value(Json::objectValue));
}

bool checkHybridDepots(CRoute4Me& sdk)
{
    const std::string url = "https://api.route4me.com/api/change_hybrid_optimization_depot.php"
                            "?api_key=key%26value&optimization_problem_id=one%20%26%20two";
    Json::Value depot(Json::objectValue);
    depot["address"] = "Depot";
    depot["lat"] = 0.25;
    depot["lng"] = -0.5;
    depot["extra"] = Json::Value();
    Json::Value selected(Json::arrayValue);
    selected.append(depot);
    selected.append(depot);
    const auto original = selected;
    Json::Value expected(Json::objectValue);
    expected["optimization_problem_id"] = "one & two";
    expected["new_depots"] = selected;
    for (bool replace : {false, true}) {
        prepare(R"({"status":true,"extra":12})");
        expected["delete_old_depots"] = replace;
        const int result = replace ? sdk.add_hybrid_optimization_depots("one & two", selected, true)
                                   : sdk.add_hybrid_optimization_depots("one & two", selected);
        if (result != 0 || original != selected || !matches("POST", url, expected) || sdk.get_json_resp()["extra"] != 12)
            return false;
    }
    prepare();
    Json::Value invalid(Json::arrayValue);
    invalid.append(false);
    if (sdk.add_hybrid_optimization_depots("", selected) != CRoute4Me::ERR_PARAM ||
        sdk.add_hybrid_optimization_depots("id", invalid) != CRoute4Me::ERR_PARAM_TP || transfers != 0)
        return false;
    prepare(R"({"status":false})");
    if (sdk.add_hybrid_optimization_depots("id", selected) != CRoute4Me::ERR_API) return false;
    prepare("{}");
    if (sdk.add_hybrid_optimization_depots("id", selected) != CRoute4Me::ERR_JSON) return false;
    responseStatus = 403;
    return sdk.add_hybrid_optimization_depots("id", selected) == CRoute4Me::ERR_HTTP;
}

bool checkPredictionAndHybrid(CRoute4Me& sdk)
{
    Json::Value body(Json::objectValue);
    body["parameters"]["algorithm_type"] = 9;
    body["parameters"]["parts"] = 20;
    body["parameters"]["route_max_duration"] = 1800;
    body["parameters"]["store_route"] = false;
    body["addresses"][0]["address"] = "Fixture depot";
    body["addresses"][0]["is_depot"] = true;
    body["addresses"][0]["lat"] = 40.0;
    body["addresses"][0]["lng"] = -74.0;
    body["addresses"].append(body["addresses"][0]);
    const auto original = body;
    prepare("{\"time_prediction\":[{\"model\":\"optimization\",\"value\":1.25,\"unit\":\"seconds\"}]}");
    if (sdk.predict_optimization_time(body) != 0 || body != original ||
        !matches("POST", "https://api.route4me.com/api.v4/predict-optimization-time.php?api_key=key%26value", body) ||
        sdk.get_json_resp()["time_prediction"][0]["value"].asDouble() != 1.25)
        return false;
    prepare();
    return sdk.get_hybrid_optimization("2027-01-02", -330) == 0 &&
        matches("GET", "https://api.route4me.com/api.v4/hybrid_date_optimization.php?api_key=key%26value"
                "&target_date_string=2027-01-02&timezone_offset_minutes=-330", Json::Value());
}

bool checkRouteId(CRoute4Me& sdk)
{
    std::string id = "stale";
    prepare("{\"routes\":[{\"route_id\":\"first\"},{\"route_id\":\"second\"}]}");
    if (optimization_example::first_route_id(sdk, "opt/1", id) != 0 || id != "first" ||
        !matches("GET", endpoint + "?api_key=key%26value&optimization_problem_id=opt%2F1&wait_for_final_state=1",
                 Json::Value(), false) || sdk.get_json_resp()["routes"].size() != 2)
        return false;
    prepare("{\"routes\":[]}");
    id = "stale";
    if (optimization_example::first_route_id(sdk, "opt", id) != 0 || !id.empty() || transfers != 1)
        return false;
    for (const char* malformed : {"[]", "{}", "{\"status\":false}", "{\"routes\":null}",
            "{\"routes\":{}}", "{\"routes\":[null]}", "{\"routes\":[{}]}",
            "{\"routes\":[{\"route_id\":null}]}", "{\"routes\":[{\"route_id\":\"\"}]}",
            "{\"routes\":[{\"route_id\":2}]}", "{\"routes\":[]} trailing",
            "{\"routes\":[],\"routes\":[{\"route_id\":\"ambiguous\"}]}"}) {
        prepare(malformed);
        id = "stale";
        if (optimization_example::first_route_id(sdk, "opt", id) != CRoute4Me::ERR_JSON || !id.empty() || transfers != 1)
            return false;
    }
    prepare();
    return optimization_example::first_route_id(sdk, nullptr, id) == CRoute4Me::ERR_PARAM && transfers == 0;
}

bool checkLegacy(CRoute4Me& sdk)
{
    Json::Value body(Json::objectValue);
    body["addresses"][0]["address"] = "Existing insertion";
    body["addresses"][0]["lat"] = 1;
    body["addresses"][0]["lng"] = 2;
    const auto original = body;
    prepare();
    if (sdk.add_address_to_optimization(body, "opt/1", false) != 0 || body != original ||
        !matches("PUT", endpoint + "?api_key=key%26value&optimization_problem_id=opt%2F1&reoptimize=0", body, false))
        return false;
    prepare();
    if (sdk.reoptimize("opt/1") != 0 ||
        !matches("PUT", endpoint + "?api_key=key%26value&optimization_problem_id=opt%2F1&reoptimize=1", Json::Value(), false))
        return false;
    Json::Value removal(Json::objectValue);
    removal["optimization_problem_ids"].append("opt/1");
    removal["optimization_problem_ids"].append("opt/1");
    removal["optimization_problem_ids"].append("opt/2");
    const auto originalRemoval = removal;
    prepare();
    return sdk.remove_optimization(removal) == 0 && removal == originalRemoval &&
        matches("DELETE", endpoint + "?api_key=key%26value", removal, false);
}

bool checkFailures(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    prepare();
    if (sdk.update_optimization(nullptr, object) != CRoute4Me::ERR_PARAM ||
        sdk.update_optimization("", object) != CRoute4Me::ERR_PARAM ||
        sdk.get_hybrid_optimization(nullptr, 0) != CRoute4Me::ERR_PARAM ||
        sdk.get_hybrid_optimization("", 0) != CRoute4Me::ERR_PARAM || transfers != 0)
        return false;
    for (const auto& invalid : {Json::Value(), Json::Value("text"), Json::Value(1), Json::Value(Json::arrayValue)}) {
        prepare();
        if (sdk.update_optimization("opt", invalid) != CRoute4Me::ERR_PARAM_TP ||
            sdk.update_optimization("opt", object, invalid) != CRoute4Me::ERR_PARAM_TP ||
            sdk.predict_optimization_time(invalid) != CRoute4Me::ERR_PARAM_TP || transfers != 0)
            return false;
    }
    for (const auto& invalid : {Json::Value(), Json::Value(Json::arrayValue), object}) {
        Json::Value options(object);
        options["option"] = invalid;
        prepare();
        if (sdk.update_optimization("opt", object, options) != CRoute4Me::ERR_PARAM_TP || transfers != 0)
            return false;
    }
    prepare();
    rejectEscape = true;
    if (sdk.update_optimization("opt", object) != CRoute4Me::ERR_CURL || transfers != 0)
        return false;
    prepare();
    transferResult = CURLE_COULDNT_CONNECT;
    if (sdk.predict_optimization_time(object) != CRoute4Me::ERR_CURL_RESP || transfers != 1)
        return false;
    prepare("invalid JSON");
    if (sdk.get_hybrid_optimization("2027-01-02", 0) != CRoute4Me::ERR_JSON || transfers != 1)
        return false;
    prepare();
    return sdk.predict_optimization_time(object) == 0 && receiver == nullptr && receiverData == nullptr;
}

bool checkStrictResponses(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    struct Failure { long status; const char* body; int expected; };
    for (int operation = 0; operation < 3; ++operation) {
        const auto call = [&]() {
            if (operation == 0) return sdk.update_optimization("opt", object);
            if (operation == 1) return sdk.get_hybrid_optimization("2027-01-02", 0);
            return sdk.predict_optimization_time(object);
        };
        for (const auto& failure : {
                Failure{400, "{\"ok\":true}", CRoute4Me::ERR_HTTP},
                Failure{503, "{\"ok\":true}", CRoute4Me::ERR_HTTP},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "not JSON", CRoute4Me::ERR_JSON},
                Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"ok\":false,\"ok\":true}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"rejected\"]}", CRoute4Me::ERR_API}}) {
            prepare("{\"stale\":true}");
            if (call() != 0 || !sdk.get_json_resp()["stale"].asBool())
                return false;
            prepare(failure.body);
            responseStatus = failure.status;
            if (call() != failure.expected || sdk.get_err_code() != failure.expected || transfers != 1 ||
                sdk.get_raw_resp() != failure.body || sdk.get_json_resp().isMember("stale") || receiver || receiverData)
                return false;
            prepare();
            if (call() != 0 || sdk.get_err_code() != 0 || !sdk.get_json_resp()["ok"].asBool())
                return false;
        }
    }
    return true;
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
    va_list args;
    va_start(args, option);
    if (option == CURLOPT_URL) pending.url = va_arg(args, const char*);
    else if (option == CURLOPT_CUSTOMREQUEST) customMethod = va_arg(args, const char*);
    else if (option == CURLOPT_HTTPGET && va_arg(args, long)) pending.method = "GET";
    else if (option == CURLOPT_POSTFIELDS) {
        pending.body = va_arg(args, const char*);
        pending.method = "POST";
    } else if (option == CURLOPT_WRITEFUNCTION) receiver = va_arg(args, curl_write_callback);
    else if (option == CURLOPT_WRITEDATA) receiverData = va_arg(args, void*);
    else if (option == CURLOPT_HTTPHEADER)
        for (auto* item = va_arg(args, curl_slist*); item; item = item->next)
            pending.headers.emplace_back(item->data);
    va_end(args);
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_perform(CURL*)
{
    captured = pending;
    if (!customMethod.empty()) captured.method = customMethod;
    ++transfers;
    if (transferResult != CURLE_OK) return transferResult;
    if (!receiver || !receiverData) return CURLE_FAILED_INIT;
    for (size_t offset = 0; offset < response.size(); offset += 7) {
        const auto length = std::min(size_t(7), response.size() - offset);
        if (receiver(response.data() + offset, 1, length, receiverData) != length)
            return CURLE_WRITE_ERROR;
    }
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_getinfo(CURL*, CURLINFO info, ...)
{
    if (info != CURLINFO_RESPONSE_CODE) return CURLE_UNKNOWN_OPTION;
    va_list args;
    va_start(args, info);
    *va_arg(args, long*) = responseStatus;
    va_end(args);
    return CURLE_OK;
}

extern "C" char* __real_curl_easy_escape(CURL*, const char*, int);
extern "C" char* __wrap_curl_easy_escape(CURL* handle, const char* text, int length)
{
    return rejectEscape ? nullptr : __real_curl_easy_escape(handle, text, length);
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = checkUpdates(sdk) && checkPredictionAndHybrid(sdk) && checkRouteId(sdk) &&
                 checkLegacy(sdk) && checkFailures(sdk) && checkStrictResponses(sdk) && checkHybridDepots(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed) std::cerr << "Optimization operation or compatibility contract failed\n";
    return passed ? 0 : 1;
}
