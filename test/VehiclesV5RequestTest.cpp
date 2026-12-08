#include "SimulatedCurl.h"

#include <iostream>
#include <sstream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/vehicles";

bool matches(const std::string& method, const std::string& path, const Json::Value& body = Json::Value(),
             const std::string& query = "")
{
    if (captured.method != method || captured.url != endpoint + path + "?api_key=key%26value" + query ||
        !detached() || usedHeaderCallback || usedMime ||
        captured.headers != std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}) return false;
    if (body.isNull()) return captured.payload.empty();
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value parsed;
    std::string errors;
    std::istringstream input(captured.payload);
    return Json::parseFromStream(reader, input, &parsed, &errors) && parsed == body;
}

bool requests(CRoute4Me& sdk)
{
    Json::Value data(Json::objectValue);
    data["vehicle_alias"] = "Caf\xc3\xa9 depot /&";
    data["vehicle_id"] = "body-value";
    data["api_key"] = "body-only";
    data["member_id"] = Json::UInt64(18446744073709551615ULL);
    data["extension"]["optional"] = Json::Value();
    data["extension"]["empty"] = "";
    data["extension"]["flag"] = false;
    data["extension"]["array"].append(7);
    data["extension"]["array"].append(7);
    const auto original = data;
    response = "{\"data\":{\"vehicle_id\":\"returned\"},\"extension\":null}";
    auto before = transfers;
    if (sdk.create_vehicle_v5(data) != 0 || transfers != before + 1 || !matches("POST", "", original) ||
        data != original || sdk.get_raw_resp() != response || sdk.get_json_resp()["data"]["vehicle_id"] != "returned") return false;
    for (const auto& item : {std::pair{"id /&+?#", "id%20%2F%26%2B%3F%23"}, std::pair{".", "%2E"},
                             std::pair{"..", "%2E%2E"}, std::pair{"caf\xc3\xa9", "caf%C3%A9"}}) {
        const std::string path = "/" + std::string(item.second);
        before = transfers;
        if (sdk.get_vehicle_v5(item.first) != 0 || !matches("GET", path) ||
            sdk.update_vehicle_v5(item.first, data) != 0 || !matches("PATCH", path, original) || data != original ||
            sdk.delete_vehicle_v5(item.first) != 0 || !matches("DELETE", path) || transfers != before + 3 ||
            !sdk.get_json_resp().isMember("extension")) return false;
    }
    response = "{\"vehicle_id\":\"one\",\"vehicle_profile_id\":17}";
    if (sdk.get_vehicle_profile_by_license_plate("plate /&+? caf\xc3\xa9") != 0 ||
        !matches("GET", "/license", Json::Value(), "&vehicle_license_plate=plate%20%2F%26%2B%3F%20caf%C3%A9") ||
        sdk.get_json_resp()["vehicle_profile_id"] != 17) return false;
    response = "{\"data\":[],\"current_page\":3,\"total\":101}";
    if (sdk.get_vehicles_paginated_v5() != 0 || !matches("GET", "/paginate") ||
        sdk.get_json_resp()["current_page"] != 3 || sdk.get_json_resp()["total"] != 101) return false;
    Json::Value options(Json::objectValue);
    options["api_key"] = Json::Value(Json::arrayValue);
    options["page"] = Json::UInt64(5000000000ULL);
    options["per_page"] = 25;
    options["show"] = "all";
    options["search_query"] = "Van + &";
    options["extension"] = 1e20;
    options["mergePagesParam"] = false;
    options["order_by"][0].append("vehicle_alias");
    options["order_by"][0].append("asc");
    options["order_by"][1].append("field /&");
    options["order_by"][1].append("desc");
    const auto originalOptions = options;
    before = transfers;
    if (sdk.get_vehicles_paginated_v5(options) != 0 || options != originalOptions || transfers != before + 1 ||
        !matches("GET", "/paginate", Json::Value(), "&extension=1e%2B20&mergePagesParam=0"
            "&order_by%5B0%5D%5B0%5D=vehicle_alias&order_by%5B0%5D%5B1%5D=asc"
            "&order_by%5B1%5D%5B0%5D=field%20%2F%26&order_by%5B1%5D%5B1%5D=desc"
            "&page=5000000000&per_page=25&search_query=Van%20%2B%20%26&show=all")) return false;
    for (const char* state : {"active", "pending", "deleted"}) {
        options = Json::Value(Json::objectValue);
        options["show"] = state;
        options["order_by"] = Json::Value(Json::arrayValue);
        if (sdk.get_vehicles_paginated_v5(options) != 0 ||
            !matches("GET", "/paginate", Json::Value(), "&show=" + std::string(state))) return false;
    }
    return true;
}

bool legacyPage(CRoute4Me& sdk)
{
    const std::string url = "https://wh.route4me.com/modules/api/vehicles?api_key=key%26value";
    response = R"({"data":[{"vehicle_id":"b"},{"vehicle_id":"a"}],"next_page_url":"https://other.invalid/next","total":9007199254740993,"extra":{"opt":false}})";
    const auto before = transfers;
    if (sdk.get_vehicles_paginated_legacy() != 0 || transfers != before + 1 ||
        captured.url != url + "&with_pagination=true" || captured.method != "GET" ||
        !captured.payload.empty() || !detached() || sdk.get_raw_resp() != response ||
        sdk.get_json_resp()["data"][0]["vehicle_id"] != "b" ||
        sdk.get_json_resp()["data"][1]["vehicle_id"] != "a" ||
        sdk.get_json_resp()["total"].asUInt64() != 9007199254740993ULL ||
        sdk.get_json_resp()["extra"]["opt"].asBool()) return false;

    Json::Value options(Json::objectValue);
    options["page"] = 0;
    options["perPage"] = Json::UInt64(9007199254740993ULL);
    const auto original = options;
    response = R"({"data":[]})";
    if (sdk.get_vehicles_paginated_legacy(options) != 0 || options != original ||
        captured.url != url + "&page=0&perPage=9007199254740993&with_pagination=true" ||
        !sdk.get_json_resp()["data"].isArray()) return false;
    const auto count = transfers;
    options["perPage"] = "10";
    if (sdk.get_vehicles_paginated_legacy(options) != CRoute4Me::ERR_PARAM_TP ||
        !sdk.get_json_resp().isNull() || !sdk.get_raw_resp().empty()) return false;
    options = Json::Value(Json::objectValue);
    options["per_page"] = 10;
    if (sdk.get_vehicles_paginated_legacy(options) != CRoute4Me::ERR_PARAM || transfers != count) return false;

    status = 202;
    if (sdk.get_vehicles_paginated_legacy() != CRoute4Me::ERR_HTTP) return false;
    status = 200;
    for (const auto* invalid : {"[]", R"({"data":{}})", "bad JSON"})
    {
        response = invalid;
        if (sdk.get_vehicles_paginated_legacy() == 0 || !detached()) return false;
    }
    response = R"({"data":[]})";
    return sdk.get_vehicles_paginated_v5() == 0 && matches("GET", "/paginate");
}

bool validation(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    const auto before = transfers;
    for (const char* id : {static_cast<const char*>(nullptr), ""}) {
        if (sdk.get_vehicle_v5(id) != CRoute4Me::ERR_PARAM || sdk.delete_vehicle_v5(id) != CRoute4Me::ERR_PARAM ||
            sdk.update_vehicle_v5(id, object) != CRoute4Me::ERR_PARAM ||
            sdk.get_vehicle_profile_by_license_plate(id) != CRoute4Me::ERR_PARAM) return false;
    }
    for (const auto& invalid : {Json::Value(), Json::Value("text"), Json::Value(true), Json::Value(Json::arrayValue)}) {
        if (sdk.create_vehicle_v5(invalid) != CRoute4Me::ERR_PARAM_TP ||
            sdk.update_vehicle_v5("id", invalid) != CRoute4Me::ERR_PARAM_TP ||
            sdk.get_vehicles_paginated_v5(invalid) != CRoute4Me::ERR_SYNTAX) return false;
    }
    for (const char* name : {"page", "per_page", "show", "search_query", "extra"}) {
        for (const auto& value : {Json::Value(), object, Json::Value(Json::arrayValue)}) {
            Json::Value options(object);
            options[name] = value;
            if (sdk.get_vehicles_paginated_v5(options) != CRoute4Me::ERR_PARAM_TP) return false;
        }
    }
    for (const char* name : {"page", "per_page"}) {
        Json::Value options(object);
        options[name] = "1";
        if (sdk.get_vehicles_paginated_v5(options) != CRoute4Me::ERR_PARAM_TP) return false;
    }
    for (const char* name : {"show", "search_query"}) {
        Json::Value options(object);
        options[name] = 1;
        if (sdk.get_vehicles_paginated_v5(options) != CRoute4Me::ERR_PARAM_TP) return false;
    }
    Json::Value options(object);
    options["show"] = "unknown";
    if (sdk.get_vehicles_paginated_v5(options) != CRoute4Me::ERR_PARAM) return false;
    options = object;
    options["order_by"] = "vehicle_alias";
    if (sdk.get_vehicles_paginated_v5(options) != CRoute4Me::ERR_PARAM_TP) return false;
    options["order_by"] = Json::Value(Json::arrayValue);
    for (const auto& invalid : {Json::Value(), Json::Value("field"), object, Json::Value(Json::arrayValue)}) {
        options["order_by"][0] = invalid;
        if (sdk.get_vehicles_paginated_v5(options) != CRoute4Me::ERR_PARAM) return false;
    }
    options["order_by"][0] = Json::Value(Json::arrayValue);
    options["order_by"][0].append("field");
    options["order_by"][0].append("up");
    if (sdk.get_vehicles_paginated_v5(options) != CRoute4Me::ERR_PARAM) return false;
    options["order_by"][0][1] = "asc";
    options["order_by[0][0]"] = "conflicting field";
    if (sdk.get_vehicles_paginated_v5(options) != CRoute4Me::ERR_PARAM) return false;
    options = object;
    options["search_query"] = "escape-failure";
    if (sdk.get_vehicles_paginated_v5(options) != CRoute4Me::ERR_CURL ||
        sdk.get_vehicle_v5("escape-failure") != CRoute4Me::ERR_CURL ||
        sdk.update_vehicle_v5("escape-failure", object) != CRoute4Me::ERR_CURL ||
        sdk.delete_vehicle_v5("escape-failure") != CRoute4Me::ERR_CURL ||
        sdk.get_vehicle_profile_by_license_plate("escape-failure") != CRoute4Me::ERR_CURL) return false;
    return transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    for (int operation = 0; operation < 6; ++operation) {
        auto call = [&] {
            if (operation == 0) return sdk.create_vehicle_v5(object);
            if (operation == 1) return sdk.get_vehicle_v5("id");
            if (operation == 2) return sdk.update_vehicle_v5("id", object);
            if (operation == 3) return sdk.delete_vehicle_v5("id");
            if (operation == 4) return sdk.get_vehicles_paginated_v5();
            return sdk.get_vehicle_profile_by_license_plate("plate");
        };
        struct Failure { long http; const char* body; int code; };
        for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{404, "{}", CRoute4Me::ERR_HTTP},
                Failure{406, "{}", CRoute4Me::ERR_HTTP}, Failure{500, "{\"ok\":true}", CRoute4Me::ERR_HTTP},
                Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "not JSON", CRoute4Me::ERR_JSON},
                Failure{200, "{} trailing", CRoute4Me::ERR_JSON}, Failure{200, "{\"x\":1,\"x\":2}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = "{\"stale\":true}";
            if (call() != 0) return false;
            status = failure.http; response = failure.body;
            const auto before = transfers;
            if (call() != failure.code || transfers != before + 1 || sdk.get_json_resp().isMember("stale") ||
                sdk.get_raw_resp() != response || !detached()) return false;
        }
        status = 200; response = "{\"data\":{}}";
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
        if (!transferFailed || !infoFailed || !setupFailed || call() != 0) return false;
    }
    Json::Value values(Json::arrayValue);
    values.append("one");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: previous\r\nLocation: previous\r\n\r\n";
    if (sdk.bulk_activate_vehicles(values) != 0 || !usedHeaderCallback || sdk.get_json_resp()["jobId"] != "previous") return false;
    status = 200; response = "{\"data\":[]}";
    if (sdk.get_vehicles_paginated_v5() != 0 || !matches("GET", "/paginate") || sdk.get_json_resp().isMember("jobId")) return false;
    status = 503; response = "{\"legacy\":true}";
    if (sdk.get_vehicles(2, 10) != 0 || sdk.get_json_resp()["legacy"] != true || usedHeaderCallback || usedMime ||
        captured.url != "https://www.route4me.com/api/vehicles/view_vehicles.php?api_key=key%26value&limit=10&offset=2" ||
        !captured.headers.empty() || !captured.payload.empty() || !detached()) return false;
    responseHeaders.clear(); status = 200; response = "{}";
    return sdk.get_vehicle_v5("id") == 0 && matches("GET", "/id");
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk);
        if (!passed) std::cerr << "Vehicle v5 request checks failed\n";
        if (passed) { passed = legacyPage(sdk); if (!passed) std::cerr << "Legacy vehicle page checks failed\n"; }
        if (passed) { passed = validation(sdk); if (!passed) std::cerr << "Vehicle v5 validation checks failed\n"; }
        if (passed) { passed = errorsAndReuse(sdk); if (!passed) std::cerr << "Vehicle v5 error/reuse checks failed\n"; }
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
