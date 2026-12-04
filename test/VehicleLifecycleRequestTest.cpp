#include "SimulatedCurl.h"

#include <iostream>
#include <sstream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/vehicles";
using Bulk = int (CRoute4Me::*)(const Json::Value&);
const std::pair<const char*, Bulk> actions[] = {
    {"activate", &CRoute4Me::bulk_activate_vehicles}, {"deactivate", &CRoute4Me::bulk_deactivate_vehicles},
    {"restore", &CRoute4Me::bulk_restore_vehicles}, {"delete", &CRoute4Me::bulk_delete_vehicles}
};

bool matches(const std::string& method, const std::string& path, const std::string& query = "",
             const Json::Value& body = Json::Value())
{
    if (captured.method != method || captured.url != endpoint + path + "?api_key=key%26value" + query ||
        !detached() || captured.headers != std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"})
        return false;
    if (body.isNull()) return captured.payload.empty();
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value decoded;
    std::string errors;
    std::istringstream input(captured.payload);
    return Json::parseFromStream(reader, input, &decoded, &errors) && decoded == body;
}

Json::Value ids()
{
    Json::Value values(Json::arrayValue);
    values.append("first /&+?");
    values.append("caf\xc3\xa9");
    values.append("first /&+?");
    return values;
}

bool envelope(CRoute4Me& sdk, int expectedStatus, const std::string& job, const std::string& location)
{
    const auto data = sdk.get_json_resp();
    return data["status"] == expectedStatus && data["jobId"] == job && data["location"] == location &&
        !data.isMember("runningTime") && sdk.get_raw_resp() == response;
}

bool requests(CRoute4Me& sdk)
{
    for (const char* state : {"active", "all", "pending", "deleted"}) {
        status = 200;
        response = "[{\"vehicle_id\":\"first\",\"custom\":null}]";
        const auto before = transfers;
        if (sdk.get_vehicles_by_state(state) != 0 || transfers != before + 1 ||
            !matches("GET", "", "&show=" + std::string(state)) || usedHeaderCallback ||
            sdk.get_json_resp()[0]["vehicle_id"] != "first") return false;
    }
    response = "[]";
    if (sdk.get_vehicles_by_state("all", "caf\xc3\xa9 /&+?") != 0 ||
        !matches("GET", "", "&search_query=caf%C3%A9%20%2F%26%2B%3F&show=all") || !sdk.get_json_resp().empty()) return false;
    const auto values = ids();
    const auto original = values;
    for (const auto& action : actions) {
        status = 202;
        response = "{\"accepted\":true,\"nested\":{\"extension\":null}}";
        responseHeaders = "HTTP/1.1 100 Continue\r\nX-Job-Id: stale\r\nLocation: stale\r\n\r\n"
                          "HTTP/1.1 202 Accepted\r\nX-Job-Id: fixture-job\r\nLocation: /jobs/fixture-job\r\n\r\n";
        const auto before = transfers;
        if ((sdk.*action.second)(values) != 0 || transfers != before + 1 || values != original ||
            !matches("POST", "/bulk/" + std::string(action.first),
                     "&vehicle_ids%5B0%5D=first%20%2F%26%2B%3F&vehicle_ids%5B1%5D=caf%C3%A9&vehicle_ids%5B2%5D=first%20%2F%26%2B%3F") ||
            !usedHeaderCallback || !envelope(sdk, 202, "fixture-job", "/jobs/fixture-job") ||
            sdk.get_json_resp()["data"]["accepted"] != true) return false;
    }
    Json::Value vehicles(Json::arrayValue), vehicle(Json::objectValue);
    vehicle["vehicle_id"] = "one";
    vehicle["vehicle_alias"] = "Caf\xc3\xa9 / &";
    vehicle["extension"]["empty"] = "";
    vehicle["extension"]["optional"] = Json::Value();
    vehicle["extension"]["flag"] = false;
    vehicle["extension"]["wide"] = Json::UInt64(18446744073709551615ULL);
    vehicles.append(vehicle);
    vehicles.append(vehicle);
    const auto originalVehicles = vehicles;
    Json::Value body(Json::objectValue);
    body["vehicles"] = vehicles;
    if (sdk.bulk_update_vehicles(vehicles) != 0 || vehicles != originalVehicles ||
        !matches("POST", "/bulk/update", "", body) || !envelope(sdk, 202, "fixture-job", "/jobs/fixture-job")) return false;

    for (const auto& item : {std::pair{"job /&+?#", "job%20%2F%26%2B%3F%23"}, std::pair{".", "%2E"},
                             std::pair{"..", "%2E%2E"}, std::pair{"caf\xc3\xa9", "caf%C3%A9"}}) {
        responseHeaders.clear();
        response = "{\"status\":\"running\",\"result\":{\"count\":2}}";
        const auto before = transfers;
        if (sdk.get_vehicle_job_status(item.first) != 0 ||
            !matches("GET", "/job-tracker/status/" + std::string(item.second)) ||
            !envelope(sdk, 202, "", "") || sdk.get_json_resp()["data"]["status"] != "running" ||
            sdk.get_vehicle_job_result(item.first) != 0 ||
            !matches("GET", "/job-tracker/result/" + std::string(item.second)) || transfers != before + 2 ||
            sdk.get_json_resp()["data"]["result"]["count"] != 2) return false;
    }
    return true;
}

bool validation(CRoute4Me& sdk)
{
    for (const auto& invalid : {Json::Value(), Json::Value("text"), Json::Value(true), Json::Value(1), Json::Value(Json::objectValue)}) {
        const auto before = transfers;
        for (const auto& action : actions)
            if ((sdk.*action.second)(invalid) != CRoute4Me::ERR_PARAM_TP) return false;
        if (sdk.bulk_update_vehicles(invalid) != CRoute4Me::ERR_PARAM_TP || transfers != before) return false;
    }
    for (const auto& invalid : {Json::Value(), Json::Value(""), Json::Value(123), Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
        auto values = ids();
        values.append(invalid);
        const auto original = values;
        const auto before = transfers;
        for (const auto& action : actions)
            if ((sdk.*action.second)(values) != CRoute4Me::ERR_PARAM || values != original) return false;
        if (transfers != before) return false;
    }
    const Json::Value empty(Json::arrayValue);
    auto before = transfers;
    for (const auto& action : actions)
        if ((sdk.*action.second)(empty) != CRoute4Me::ERR_PARAM) return false;
    if (sdk.bulk_update_vehicles(empty) != CRoute4Me::ERR_PARAM || transfers != before) return false;
    for (const auto& invalid : {Json::Value(), Json::Value(""), Json::Value(1), Json::Value(Json::objectValue)}) {
        Json::Value vehicles(Json::arrayValue), vehicle(Json::objectValue);
        vehicle["vehicle_id"] = invalid;
        vehicles.append(vehicle);
        before = transfers;
        if (sdk.bulk_update_vehicles(vehicles) != CRoute4Me::ERR_PARAM || transfers != before) return false;
        vehicles[0] = invalid;
        if (sdk.bulk_update_vehicles(vehicles) != CRoute4Me::ERR_PARAM || transfers != before) return false;
    }
    for (const char* id : {static_cast<const char*>(nullptr), ""}) {
        before = transfers;
        if (sdk.get_vehicle_job_status(id) != CRoute4Me::ERR_PARAM || sdk.get_vehicle_job_result(id) != CRoute4Me::ERR_PARAM ||
            sdk.get_vehicles_by_state(id) != CRoute4Me::ERR_PARAM || transfers != before) return false;
    }
    before = transfers;
    if (sdk.get_vehicles_by_state("inactive") != CRoute4Me::ERR_PARAM ||
        sdk.get_vehicle_job_status("escape-failure") != CRoute4Me::ERR_CURL ||
        sdk.get_vehicle_job_result("escape-failure") != CRoute4Me::ERR_CURL || transfers != before || !detached()) return false;
    auto values = ids();
    values[1] = "escape-failure";
    for (const auto& action : actions)
        if ((sdk.*action.second)(values) != CRoute4Me::ERR_CURL || transfers != before) return false;
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (int operation = 0; operation < 8; ++operation) {
        auto call = [&] {
            if (operation < 4) return (sdk.*actions[operation].second)(ids());
            if (operation == 4) {
                Json::Value vehicles(Json::arrayValue), vehicle(Json::objectValue);
                vehicle["vehicle_id"] = "fixture";
                vehicles.append(vehicle);
                return sdk.bulk_update_vehicles(vehicles);
            }
            if (operation == 5) return sdk.get_vehicle_job_status("fixture");
            if (operation == 6) return sdk.get_vehicle_job_result("fixture");
            return sdk.get_vehicles_by_state("active");
        };
        for (long failure : {303L, 404L, 406L, 500L}) {
            status = failure;
            response = "{\"status\":true}";
            responseHeaders = "HTTP/1.1 303 See Other\r\nLocation: https://example.invalid/not-followed\r\n\r\n";
            const auto before = transfers;
            if (call() != CRoute4Me::ERR_HTTP || transfers != before + 1 || !sdk.get_json_resp().isNull() || !detached()) return false;
        }
        status = operation == 7 ? 200 : 202;
        responseHeaders.clear();
        for (const char* invalid : {"not JSON", "{} trailing"}) {
            response = invalid;
            if (call() != CRoute4Me::ERR_JSON || !sdk.get_json_resp().isNull() || !detached()) return false;
        }
        response = "{\"errors\":[\"denied\"]}";
        if (call() != CRoute4Me::ERR_API || sdk.get_json_resp()["errors"][0] != "denied") return false;
        response.clear();
        if (operation != 7) {
            if (call() != 0 || !envelope(sdk, 202, "", "") || !sdk.get_json_resp()["data"].isNull()) return false;
        } else if (call() != CRoute4Me::ERR_CURL_EMPTY) return false;
        status = 204;
        if (call() != CRoute4Me::ERR_CURL_EMPTY) return false;
        status = 200;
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
        if (!transferFailed || !infoFailed || !setupFailed || call() != 0) return false;
    }
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: previous\r\nLocation: previous\r\n\r\n";
    status = 202;
    if (sdk.bulk_activate_vehicles(ids()) != 0 || !usedHeaderCallback) return false;
    status = 503;
    response = "{\"legacy\":true}";
    if (sdk.get_vehicles(2, 10) != 0 || sdk.get_json_resp()["legacy"] != true || usedHeaderCallback ||
        captured.url != "https://www.route4me.com/api/vehicles/view_vehicles.php?api_key=key%26value&limit=10&offset=2" ||
        captured.method != "GET" || !captured.payload.empty() || !captured.headers.empty() || !detached()) return false;
    status = 200;
    response = "[]";
    if (sdk.get_vehicles_by_state("active") != 0 || !matches("GET", "", "&show=active") || usedHeaderCallback) return false;
    responseHeaders.clear();
    return true;
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk);
        if (!passed) std::cerr << "Vehicle lifecycle request checks failed\n";
        if (passed) {
            passed = validation(sdk);
            if (!passed) std::cerr << "Vehicle lifecycle validation checks failed\n";
        }
        if (passed) {
            passed = errorsAndReuse(sdk);
            if (!passed) std::cerr << "Vehicle lifecycle error or reuse checks failed\n";
        }
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
