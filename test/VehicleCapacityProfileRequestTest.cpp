#include "SimulatedCurl.h"

#include <iostream>
#include <sstream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/vehicle-capacity-profiles";

bool matches(const std::string& method, const std::string& path = "", const Json::Value& body = Json::Value(),
             const std::string& query = "api_key=key%26value")
{
    if (captured.method != method || captured.url != endpoint + path + "?" + query || !detached() ||
        captured.headers != std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"})
        return false;
    if (body.isNull()) return captured.payload.empty();
    Json::Value decoded;
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    std::istringstream input(captured.payload);
    return Json::parseFromStream(reader, input, &decoded, &errors) && decoded == body;
}

bool requests(CRoute4Me& sdk)
{
    response = "{\"data\":[{\"vehicle_capacity_profile_id\":5,\"name\":\"van\"}],\"total\":1}";
    auto before = transfers;
    if (sdk.get_vehicle_capacity_profiles() != 0 || transfers != before + 1 || !matches("GET") ||
        sdk.get_json_resp()["data"][0]["name"] != "van" || sdk.get_raw_resp() != response)
        return false;
    Json::Value options(Json::objectValue);
    options["page"] = Json::UInt64(5000000000ULL);
    options["per_page"] = 25;
    options["filters"] = "{\"search_query\":\"Van + &\"}";
    options["max_volume"] = 1e20;
    options["mergePagesParam"] = false;
    options["api_key"] = Json::Value(Json::arrayValue);
    const auto originalOptions = options;
    if (sdk.get_vehicle_capacity_profiles(options) != 0 || options != originalOptions ||
        !matches("GET", "", Json::Value(), "api_key=key%26value&filters=%7B%22search_query%22%3A%22Van%20%2B%20%26%22%7D"
                 "&max_volume=1e%2B20&mergePagesParam=false&page=5000000000&per_page=25"))
        return false;

    Json::Value data(Json::objectValue);
    data["name"] = "Caf\xc3\xa9 van";
    data["max_volume"] = 99.99;
    data["max_weight"] = 300;
    data["max_items_number"] = 50;
    data["max_revenue"] = 0;
    data["max_weight_unit"] = "kg";
    data["max_volume_unit"] = "cu m";
    data["root_member_id"] = Json::Int64(5000000000LL);
    data["extension"]["optional"] = Json::Value();
    data["extension"]["enabled"] = false;
    data["extension"]["items"].append("repeat");
    data["extension"]["items"].append("repeat");
    data["api_key"] = "body-only";
    const auto original = data;
    response = "{\"data\":{\"vehicle_capacity_profile_id\":5,\"name\":\"van\"},\"extension\":null}";
    before = transfers;
    if (sdk.create_vehicle_capacity_profile(data) != 0 || transfers != before + 1 ||
        data != original || !matches("POST", "", original) || !sdk.get_json_resp().isMember("extension"))
        return false;
    for (const auto& item : {std::pair{"5", "/5"}, std::pair{"id /&+?#", "/id%20%2F%26%2B%3F%23"},
                             std::pair{".", "/%2E"}, std::pair{"..", "/%2E%2E"},
                             std::pair{"caf\xc3\xa9", "/caf%C3%A9"}}) {
        before = transfers;
        if (sdk.get_vehicle_capacity_profile(item.first) != 0 || !matches("GET", item.second) ||
            sdk.update_vehicle_capacity_profile(item.first, data) != 0 || !matches("PATCH", item.second, original) ||
            data != original || sdk.delete_vehicle_capacity_profile(item.first) != 0 ||
            !matches("DELETE", item.second) || transfers != before + 3)
            return false;
    }
    return sdk.get_vehicle_capacity_profiles() == 0 && matches("GET");
}

bool validation(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    for (const auto& invalid : {Json::Value(), Json::Value("text"), Json::Value(true), Json::Value(Json::arrayValue)}) {
        const auto before = transfers;
        if (sdk.create_vehicle_capacity_profile(invalid) != CRoute4Me::ERR_PARAM_TP ||
            sdk.update_vehicle_capacity_profile("1", invalid) != CRoute4Me::ERR_PARAM_TP ||
            sdk.get_vehicle_capacity_profiles(invalid) != CRoute4Me::ERR_SYNTAX || transfers != before)
            return false;
    }
    for (const char* id : {static_cast<const char*>(nullptr), ""}) {
        const auto before = transfers;
        if (sdk.get_vehicle_capacity_profile(id) != CRoute4Me::ERR_PARAM ||
            sdk.delete_vehicle_capacity_profile(id) != CRoute4Me::ERR_PARAM ||
            sdk.update_vehicle_capacity_profile(id, object) != CRoute4Me::ERR_PARAM || transfers != before)
            return false;
    }
    for (const auto& invalid : {Json::Value(), object, Json::Value(Json::arrayValue)}) {
        Json::Value options(object);
        options["nested"] = invalid;
        const auto original = options;
        const auto before = transfers;
        if (sdk.get_vehicle_capacity_profiles(options) != CRoute4Me::ERR_PARAM_TP ||
            sdk.get_err_msg().empty() || options != original || transfers != before)
            return false;
    }
    const auto before = transfers;
    return sdk.get_vehicle_capacity_profile("escape-failure") == CRoute4Me::ERR_CURL &&
        transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    struct Failure { long status; const char* body; int code; };
    for (int operation = 0; operation < 5; ++operation) {
        auto call = [&] {
            if (operation == 0) return sdk.get_vehicle_capacity_profiles();
            if (operation == 1) return sdk.create_vehicle_capacity_profile(object);
            if (operation == 2) return sdk.get_vehicle_capacity_profile("1");
            if (operation == 3) return sdk.update_vehicle_capacity_profile("1", object);
            return sdk.delete_vehicle_capacity_profile("1");
        };
        for (const auto& failure : {Failure{403, "{}", CRoute4Me::ERR_HTTP}, Failure{500, "{}", CRoute4Me::ERR_HTTP},
                Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"data\":[],\"data\":[1]}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200;
            response = "{\"stale\":true}";
            if (call() != 0) return false;
            status = failure.status;
            response = failure.body;
            const auto before = transfers;
            const int code = call();
            if (code != failure.code || transfers != before + 1 || sdk.get_json_resp().isMember("stale") || !detached()) {
                std::cerr << "Failure case: operation=" << operation << " HTTP=" << status << " SDK=" << code << '\n';
                return false;
            }
        }
        status = 200;
        response = "{\"data\":{}}";
        transferResult = CURLE_RECV_ERROR;
        const bool transferFailed = call() == CRoute4Me::ERR_CURL_RESP && detached();
        transferResult = CURLE_OK;
        failInfo = true;
        const bool infoFailed = call() == CRoute4Me::ERR_CURL_RESP && detached();
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        const bool setupFailed = call() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached();
        failSetopt = false;
        if (!transferFailed || !infoFailed || !setupFailed || call() != 0 || !detached()) return false;
    }
    // Commercial profiles and legacy vehicle lists keep their separate paths.
    if (sdk.get_vehicle_profiles() != 0 ||
        captured.url != "https://wh.route4me.com/modules/api/v5.0/vehicle-profiles?api_key=key%26value") return false;
    if (sdk.get_vehicles(5, 10) != 0 || captured.method != "GET" || !captured.headers.empty() ||
        !captured.payload.empty() || captured.url !=
        "https://www.route4me.com/api/vehicles/view_vehicles.php?api_key=key%26value&limit=10&offset=5") return false;
    return sdk.get_vehicle_capacity_profiles() == 0 && matches("GET");
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk);
        if (!passed) std::cerr << "Capacity request contract failed\n";
        if (passed) { passed = validation(sdk); if (!passed) std::cerr << "Capacity validation failed\n"; }
        if (passed) { passed = errorsAndReuse(sdk); if (!passed) std::cerr << "Capacity errors or reuse failed\n"; }
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
