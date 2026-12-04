#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/recurring-routes";

bool matches(const char* method, const std::string& path, const Json::Value& body = Json::Value(), const std::string& query = "")
{
    CHECK(captured.method == method && captured.url == base + path + "?api_key=key%26value" + query);
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    if (body.isNull()) CHECK(captured.payload.empty());
    else {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        Json::Value decoded;
        std::string errors;
        std::istringstream input(captured.payload);
        CHECK(Json::parseFromStream(reader, input, &decoded, &errors) && decoded == body);
    }
    return true;
}

int call(CRoute4Me& sdk, int operation, const Json::Value& body = Json::Value(Json::objectValue))
{
    if (operation == 0) return sdk.create_master_route(body);
    if (operation == 1) return sdk.create_route_schedule(body);
    return sdk.check_scheduled_route_copy("id");
}

bool requests(CRoute4Me& sdk)
{
    Json::Value data(Json::objectValue);
    data["route_id"] = "route /&+? caf\xc3\xa9";
    data["route_name"] = "Recurring route";
    data["member_id"] = Json::Int64(5000000000LL);
    data["vehicle_id"] = "vehicle";
    data["schedule_uid"] = "uid";
    data["timezone"] = "America/New_York";
    data["sync"] = false;
    data["advance_interval"] = 1;
    data["advance_schedule_interval_days"] = 0;
    data["schedule_blacklist"].append("2026-12-03");
    data["schedule_blacklist"].append("2026-12-03");
    data["schedule"] = "{\"enabled\":true,\"mode\":\"daily\",\"daily\":{\"every\":2}}";
    data["extension"]["wide"] = Json::UInt64(18446744073709551615ULL);
    data["extension"]["null"] = Json::Value();
    data["api_key"] = "body-only";
    const auto original = data;
    response = "{\"status\":true,\"data\":{\"route_id\":\"route\"},\"extension\":null}";
    auto before = transfers;
    CHECK(sdk.create_master_route(data) == 0 && data == original && transfers == before + 1);
    CHECK(matches("POST", "/master-routes", original));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["data"]["route_id"] == "route");
    // Preserve the .NET array representation as well as the PHP/cURL JSON string.
    data["schedule"] = Json::Value(Json::arrayValue);
    Json::Value entry(Json::objectValue);
    entry["enabled"] = true;
    data["schedule"].append(entry);
    const auto arrayBody = data;
    response = "{\"status\":true}";
    CHECK(sdk.create_master_route(data) == 0 && data == arrayBody && matches("POST", "/master-routes", arrayBody));

    Json::Value route(Json::objectValue);
    route["route_id"] = "0001";
    route["schedule_uid"] = "uid";
    route["member_id"] = Json::Int64(5000000000LL);
    route["vehicle_id"] = "vehicle";
    route["extension"] = data["extension"];
    const auto routeOriginal = route;
    response = "{\"data\":[{\"route_id\":\"0001\",\"schedule_uid\":\"uid\"}],\"extension\":null}";
    before = transfers;
    CHECK(sdk.create_route_schedule(route) == 0 && route == routeOriginal && transfers == before + 1);
    CHECK(matches("POST", "/route-schedules", routeOriginal));
    CHECK(sdk.get_json_resp()["data"][0]["route_id"] == "0001" && sdk.get_raw_resp() == response);
    response = "{\"data\":[]}";
    CHECK(sdk.create_route_schedule(route) == 0 && sdk.get_json_resp()["data"].empty());

    for (const char* reply : {"{\"status\":true,\"extension\":null}", "{\"status\":false,\"extension\":null}"}) {
        response = reply;
        before = transfers;
        CHECK(sdk.check_scheduled_route_copy("route /&+? caf\xc3\xa9") == 0 && transfers == before + 1);
        CHECK(matches("GET", "/scheduled-routes/is-copy/route%20%2F%26%2B%3F%20caf%C3%A9"));
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["status"].isBool());
    }
    CHECK(sdk.get_json_resp()["status"] == false);
    CHECK(sdk.check_scheduled_route_copy(".") == 0 && matches("GET", "/scheduled-routes/is-copy/%2E"));
    CHECK(sdk.check_scheduled_route_copy("..") == 0 && matches("GET", "/scheduled-routes/is-copy/%2E%2E"));
    response = "{\"status\":false,\"message\":\"kept\"}";
    CHECK(sdk.create_master_route(data) == CRoute4Me::ERR_API && sdk.get_json_resp()["message"] == "kept");
    CHECK(sdk.get_raw_resp() == response);
    return true;
}

bool scheduleDefinitions(CRoute4Me& sdk)
{
    response = R"({"data":[{"schedule_uid":"one"}],"extension":null})";
    CHECK(sdk.get_schedules() == 0 && matches("GET", "/schedules"));
    CHECK(sdk.get_json_resp()["data"][0]["schedule_uid"] == "one" && sdk.get_json_resp().isMember("extension"));
    Json::Value data(Json::objectValue);
    data["schedule"] = R"({"mode":"daily"})";
    data["schedule_blacklist"].append("2027-01-01");
    const auto original = data;
    CHECK(sdk.create_schedule(data) == 0 && matches("POST", "/schedules", data) && data == original);
    CHECK(sdk.delete_schedule("id /&") == 0 && matches("DELETE", "/schedules/id%20%2F%26", {}, "&with_routes=false"));
    CHECK(sdk.delete_schedule("id", true) == 0 && matches("DELETE", "/schedules/id", {}, "&with_routes=true"));
    Json::Value selection(Json::objectValue);
    selection["route_id"] = "route";
    selection["schedule_id"] = "schedule";
    selection["route_date"] = "2027-01-02";
    response = R"({"parent_route_id":"route","scheduled_routes":["copy"],"extra":false})";
    CHECK(sdk.get_scheduled_route_copies(selection) == 0 &&
          matches("POST", "/scheduled-routes/get-copies", selection));
    CHECK(sdk.get_json_resp()["scheduled_routes"][0] == "copy" && sdk.get_json_resp()["extra"] == false);
    const auto before = transfers;
    CHECK(sdk.delete_schedule(nullptr) == CRoute4Me::ERR_PARAM && sdk.delete_schedule("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.create_schedule(Json::Value()) == CRoute4Me::ERR_PARAM_TP &&
          sdk.get_scheduled_route_copies(Json::Value(Json::arrayValue)) == CRoute4Me::ERR_PARAM_TP && transfers == before);
    status = 403;
    CHECK(sdk.delete_schedule("id") == CRoute4Me::ERR_HTTP && detached());
    status = 200;
    response = R"({"data":[]})";
    CHECK(sdk.get_schedules() == 0 && sdk.get_json_resp()["data"].empty() && detached());
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"), Json::Value(Json::arrayValue)}) {
        CHECK(sdk.create_master_route(bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.create_route_schedule(bad) == CRoute4Me::ERR_PARAM_TP);
    }
    CHECK(sdk.check_scheduled_route_copy(nullptr) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.check_scheduled_route_copy("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.check_scheduled_route_copy("escape-failure") == CRoute4Me::ERR_CURL);
    CRoute4Me badKey("escape-failure");
    for (int operation = 0; operation < 3; ++operation) CHECK(call(badKey, operation) == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    for (int operation : {0, 2}) {
        for (const char* bad : {"{}", "[]", "false", "{\"status\":null}", "{\"status\":1}", "{\"status\":\"true\"}"}) {
            response = bad;
            CHECK(call(sdk, operation) == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response);
        }
    }
    for (const char* bad : {"{}", "[]", "{\"data\":null}", "{\"data\":{}}", "{\"data\":1}"}) {
        response = bad;
        CHECK(call(sdk, 1) == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response);
    }
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (int operation = 0; operation < 3; ++operation) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{404, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "not JSON", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"status\":true,\"status\":false}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = "{\"status\":true,\"data\":[],\"stale\":true}";
            CHECK(call(sdk, operation) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call(sdk, operation) == failure.error && transfers == before + 1 && detached());
            CHECK(!sdk.get_json_resp().isMember("stale") && sdk.get_raw_resp() == response);
        }
        status = 200; response = "{\"status\":true,\"data\":[]}";
        transferResult = CURLE_RECV_ERROR;
        CHECK(call(sdk, operation) == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK(call(sdk, operation) == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        CHECK(call(sdk, operation) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call(sdk, operation) == 0 && detached());
    }
    Json::Value ids(Json::arrayValue);
    ids.append("one");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = "{\"status\":false}";
    CHECK(sdk.check_scheduled_route_copy("id") == 0 && matches("GET", "/scheduled-routes/is-copy/id"));
    CHECK(!sdk.get_json_resp().isMember("jobId"));
    // The extended helper retains all four pre-existing strict operations.
    response = "{\"data\":[]}";
    CHECK(sdk.get_schedule("uid") == 0 && matches("GET", "/schedules/uid"));
    CHECK(sdk.get_route_schedule("route") == 0 && matches("GET", "/route-schedules/route"));
    CHECK(sdk.get_route_schedule_preview("route", "2026-12-01", "2026-12-31") == 0);
    CHECK(matches("GET", "/route-schedules/route/preview", Json::Value(), "&end=2026-12-31&start=2026-12-01"));
    const Json::Value body(Json::objectValue);
    CHECK(sdk.replace_route_schedule("route", body) == 0 && matches("PUT", "/route-schedules/replace/route", body));
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.update_route_schedule("route", body) == 0 && matches("PUT", "/route-schedules/route", body));
    responseHeaders.clear(); status = 200; response = "{\"status\":true}";
    return sdk.create_master_route(body) == 0 && matches("POST", "/master-routes", body);
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk) && validation(sdk) && errorsAndReuse(sdk) && scheduleDefinitions(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
