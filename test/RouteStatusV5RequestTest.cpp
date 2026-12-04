#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/route-status";

bool matches(const char* method, const std::string& path, const Json::Value& body = Json::Value(),
             const std::string& extraQuery = "")
{
    if (captured.method != method || captured.url != endpoint + path + "?api_key=key%26value" + extraQuery ||
        !detached() || usedHeaderCallback || usedMime ||
        captured.headers != std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"})
        return false;
    if (body.isNull()) return captured.payload.empty();
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value decoded;
    std::string errors;
    std::istringstream input(captured.payload);
    return Json::parseFromStream(reader, input, &decoded, &errors) && decoded == body;
}

Json::Value routeIds()
{
    Json::Value ids(Json::arrayValue);
    ids.append("route-A");
    ids.append("route-A");
    ids.append("route-B");
    return ids;
}

bool requests(CRoute4Me& sdk)
{
    Json::Value data(Json::objectValue);
    data["status"] = "paused";
    data["lat"] = 38.178844;
    data["lng"] = -85.774864;
    data["event_timestamp"] = Json::Int64(5000000000LL);
    data["extension"]["text"] = "caf\xc3\xa9 + &";
    data["extension"]["null"] = Json::Value();
    data["extension"]["wide"] = std::numeric_limits<Json::UInt64>::max();
    data["extension"]["values"].append("repeat");
    data["extension"]["values"].append("repeat");
    data["api_key"] = "body-only";
    const auto original = data;
    response = "{\"route_id\":\"route-A\",\"status\":\"paused\",\"planned_at\":5000000000,\"completed_at\":null}";
    for (const auto& id : {std::pair{"route-A", "/route-A"}, std::pair{"id /&+?#", "/id%20%2F%26%2B%3F%23"},
                           std::pair{".", "/%2E"}, std::pair{"..", "/%2E%2E"}, std::pair{"caf\xc3\xa9", "/caf%C3%A9"}}) {
        const auto before = transfers;
        if (sdk.get_route_status(id.first) != 0 || !matches("GET", id.second) ||
            sdk.get_json_resp()["status"].asString() != "paused" || sdk.get_raw_resp() != response ||
            sdk.update_route_status(id.first, data) != 0 || !matches("POST", id.second, original) || data != original ||
            sdk.rollback_route_status(id.first) != 0 || !matches("GET", std::string(id.second) + "/rollback") ||
            transfers != before + 3) return false;
    }
    Json::Value options(Json::objectValue);
    options["api_key"] = Json::Value(Json::arrayValue); // Constructor credential overrides options.
    options["order_by"] = "asc";
    options["start"] = std::numeric_limits<Json::Int64>::min();
    options["end"] = std::numeric_limits<Json::UInt64>::max();
    options["extra &"] = "caf\xc3\xa9 +";
    options["scientific"] = 1.0e20;
    const auto originalOptions = options;
    response = "{\"data\":[{\"status\":\"started\",\"event_timestamp\":5000000000}],\"extra\":null}";
    if (sdk.get_route_status_history("route/A", options) != 0 || options != originalOptions ||
        !matches("GET", "/route%2FA/history", Json::Value(),
                 "&end=18446744073709551615&extra%20%26=caf%C3%A9%20%2B&order_by=asc&scientific=1e%2B20&start=-9223372036854775808") ||
        sdk.get_json_resp()["data"][0]["event_timestamp"].asUInt64() != 5000000000ULL) return false;
    response = "{\"data\":[]}";
    if (sdk.get_route_status_history("route-A") != 0 || !matches("GET", "/route-A/history") ||
        !sdk.get_json_resp()["data"].empty()) return false;
    options = Json::Value(Json::objectValue);
    options["order_by"] = "desc";
    options["start"] = 0;
    options["end"] = 1;
    if (sdk.get_route_status_history("route-A", options) != 0 ||
        !matches("GET", "/route-A/history", Json::Value(), "&end=1&order_by=desc&start=0")) return false;
    auto ids = routeIds();
    ids.append(std::string("nul\0id", 6));
    ids.append("caf\xc3\xa9");
    const auto originalIds = ids;
    Json::Value expected(Json::objectValue);
    expected["route_ids"] = originalIds;
    response = "{\"data\":[{\"route_id\":\"route-A\",\"status\":\"planned\"}]}";
    return sdk.set_routes_planned(ids) == 0 && ids == originalIds && matches("POST", "/planned", expected) &&
        sdk.get_json_resp()["data"][0]["status"].asString() == "planned";
}

bool validation(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    for (const char* id : {static_cast<const char*>(nullptr), ""}) {
        const auto before = transfers;
        if (sdk.get_route_status(id) != CRoute4Me::ERR_PARAM ||
            sdk.get_route_status_history(id) != CRoute4Me::ERR_PARAM ||
            sdk.update_route_status(id, object) != CRoute4Me::ERR_PARAM ||
            sdk.rollback_route_status(id) != CRoute4Me::ERR_PARAM || transfers != before) return false;
    }
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"),
                            Json::Value(Json::arrayValue)}) {
        const auto before = transfers;
        if (sdk.update_route_status("route", bad) != CRoute4Me::ERR_PARAM_TP ||
            sdk.get_route_status_history("route", bad) != CRoute4Me::ERR_PARAM_TP ||
            sdk.set_routes_planned(bad) != CRoute4Me::ERR_PARAM_TP || transfers != before) return false;
    }
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value(""),
                            Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
        auto ids = routeIds();
        ids.append(bad);
        const auto before = transfers;
        if (sdk.set_routes_planned(ids) != CRoute4Me::ERR_PARAM_TP || transfers != before) return false;
    }
    if (sdk.set_routes_planned(object) != CRoute4Me::ERR_PARAM_TP) return false;
    for (const auto& bad : {Json::Value(), Json::Value("0"), Json::Value(true), Json::Value(1.0),
                            Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
        for (const char* field : {"start", "end"}) {
            Json::Value options(Json::objectValue);
            options[field] = bad;
            const auto before = transfers;
            if (sdk.get_route_status_history("route", options) != CRoute4Me::ERR_PARAM_TP || transfers != before)
                return false;
        }
    }
    for (const auto& bad : {Json::Value(), Json::Value("ASC"), Json::Value(""), Json::Value(1), Json::Value(true)}) {
        Json::Value options(Json::objectValue);
        options["order_by"] = bad;
        const auto before = transfers;
        if (sdk.get_route_status_history("route", options) != CRoute4Me::ERR_PARAM_TP || transfers != before)
            return false;
    }
    for (const auto& bad : {Json::Value(), Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
        Json::Value options(Json::objectValue);
        options["extension"] = bad;
        const auto before = transfers;
        if (sdk.get_route_status_history("route", options) != CRoute4Me::ERR_PARAM_TP || transfers != before)
            return false;
    }
    const auto before = transfers;
    if (sdk.get_route_status("escape-failure") != CRoute4Me::ERR_CURL ||
        sdk.get_route_status_history("escape-failure") != CRoute4Me::ERR_CURL ||
        sdk.update_route_status("escape-failure", object) != CRoute4Me::ERR_CURL ||
        sdk.rollback_route_status("escape-failure") != CRoute4Me::ERR_CURL || transfers != before) return false;
    CRoute4Me badKey("escape-failure");
    return badKey.get_route_status("route") == CRoute4Me::ERR_CURL &&
        badKey.set_routes_planned(routeIds()) == CRoute4Me::ERR_CURL && transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    struct Failure { long status; const char* body; int code; };
    const Json::Value object(Json::objectValue);
    for (int operation = 0; operation < 5; ++operation) {
        auto call = [&] {
            if (operation == 0) return sdk.get_route_status("route-A");
            if (operation == 1) return sdk.get_route_status_history("route-A");
            if (operation == 2) return sdk.update_route_status("route-A", object);
            if (operation == 3) return sdk.rollback_route_status("route-A");
            return sdk.set_routes_planned(routeIds());
        };
        for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{403, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{\"status\":\"planned\"}", CRoute4Me::ERR_HTTP},
                Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "[", CRoute4Me::ERR_JSON},
                Failure{200, "{} trailing", CRoute4Me::ERR_JSON}, Failure{200, "1", CRoute4Me::ERR_JSON},
                Failure{200, "{\"status\":\"planned\",\"status\":\"paused\"}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200;
            response = "{\"stale\":true}";
            if (call() != 0) return false;
            status = failure.status;
            response = failure.body;
            const auto before = transfers;
            const auto result = call();
            if (result != failure.code || transfers != before + 1 || !detached() || usedHeaderCallback ||
                (sdk.get_json_resp().isObject() && sdk.get_json_resp().isMember("stale"))) {
                std::cerr << "Failure case: operation=" << operation << " HTTP=" << status << " SDK=" << result << '\n';
                return false;
            }
        }
        status = 200;
        response = "{\"status\":\"planned\"}";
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
    // Preserve the legacy optimization queue request and its header behavior.
    response = "{}";
    if (sdk.get_route_q() != 0 || !captured.headers.empty() || !captured.payload.empty() ||
        captured.url != "https://www.route4me.com/api.v4/optimization_problem.php?api_key=key%26value&limit=10&offset=0") return false;
    return sdk.get_route_status("route-A") == 0 && matches("GET", "/route-A");
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk);
        if (!passed) std::cerr << "Route status requests failed\n";
        if (passed) { passed = validation(sdk); if (!passed) std::cerr << "Route status validation failed\n"; }
        if (passed) { passed = errorsAndReuse(sdk); if (!passed) std::cerr << "Route status errors/reuse failed\n"; }
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
