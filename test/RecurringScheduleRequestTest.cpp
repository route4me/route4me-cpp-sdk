#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/recurring-routes";

bool matches(const char* method, const std::string& path, const Json::Value& body = Json::Value(),
             const std::string& query = "")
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

int call(CRoute4Me& sdk, int operation, const char* id = "id", const Json::Value& body = Json::Value(Json::objectValue))
{
    if (operation == 0) return sdk.get_schedule(id);
    if (operation == 1) return sdk.get_route_schedule(id);
    if (operation == 2) return sdk.get_route_schedule_preview(id, "2026-12-01", "2026-12-31");
    return sdk.replace_route_schedule(id, body);
}

bool requests(CRoute4Me& sdk)
{
    response = "{\"data\":{\"schedule_uid\":\"uid\",\"name\":\"Example\",\"optional\":null}}";
    for (const auto& id : {std::pair{"id /&+?#", "/id%20%2F%26%2B%3F%23"},
                           std::pair{".", "/%2E"}, std::pair{"..", "/%2E%2E"}, std::pair{"caf\xc3\xa9", "/caf%C3%A9"}}) {
        const auto before = transfers;
        CHECK(sdk.get_schedule(id.first) == 0 && matches("GET", "/schedules" + std::string(id.second)));
        CHECK(sdk.get_route_schedule(id.first) == 0 && matches("GET", "/route-schedules" + std::string(id.second)));
        CHECK(sdk.get_json_resp()["data"]["optional"].isNull() && sdk.get_raw_resp() == response);
        CHECK(transfers == before + 2);
    }
    response = "{\"data\":[\"2026-12-02\",\"2026-12-04\"],\"extension\":null}";
    CHECK(sdk.get_route_schedule_preview("route/A", "2026-12-01", "2026-12-31") == 0);
    CHECK(matches("GET", "/route-schedules/route%2FA/preview", Json::Value(), "&end=2026-12-31&start=2026-12-01"));
    CHECK(sdk.get_json_resp()["data"].size() == 2 && sdk.get_raw_resp() == response);
    response = "[]";
    CHECK(sdk.get_route_schedule_preview("route", "start +&", "end/?") == 0);
    CHECK(matches("GET", "/route-schedules/route/preview", Json::Value(), "&end=end%2F%3F&start=start%20%2B%26"));
    CHECK(sdk.get_json_resp().isArray() && sdk.get_json_resp().empty());

    Json::Value data(Json::objectValue);
    data["member_id"] = Json::Int64(5000000000LL);
    data["vehicle_id"] = "vehicle";
    data["schedule_uid"] = "uid";
    data["name"] = "Caf\xc3\xa9 + &";
    data["timezone"] = "America/New_York";
    data["advance_interval"] = 2;
    data["advance_schedule_interval_days"] = 5;
    data["schedule_blacklist"].append("2026-12-03");
    data["schedule_blacklist"].append("2026-12-03");
    data["schedule"] = "{\"enabled\":true,\"mode\":\"daily\",\"daily\":{\"every\":2}}";
    data["api_key"] = "body-only";
    data["extension"]["wide"] = std::numeric_limits<Json::UInt64>::max();
    data["extension"]["null"] = Json::Value();
    response = "{\"data\":{\"route_id\":\"route\",\"schedule_uid\":\"uid\"}}";
    const auto original = data;
    CHECK(sdk.replace_route_schedule("route/A", data) == 0 && data == original);
    CHECK(matches("PUT", "/route-schedules/replace/route%2FA", original));
    // .NET models schedule as a JSON array; PHP documents a JSON string.
    // Preserve either representation instead of coercing the caller's value.
    Json::Value entry(Json::objectValue);
    entry["enabled"] = true;
    data["schedule"] = Json::Value(Json::arrayValue);
    data["schedule"].append(entry);
    const auto arrayBody = data;
    CHECK(sdk.replace_route_schedule("..", data) == 0 && data == arrayBody);
    CHECK(matches("PUT", "/route-schedules/replace/%2E%2E", arrayBody));
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (int operation = 0; operation < 4; ++operation) {
        CHECK(call(sdk, operation, nullptr) == CRoute4Me::ERR_PARAM);
        CHECK(call(sdk, operation, "") == CRoute4Me::ERR_PARAM);
        CHECK(call(sdk, operation, "escape-failure") == CRoute4Me::ERR_CURL);
    }
    for (const char* bad : {static_cast<const char*>(nullptr), ""}) {
        CHECK(sdk.get_route_schedule_preview("route", bad, "2026-12-31") == CRoute4Me::ERR_PARAM);
        CHECK(sdk.get_route_schedule_preview("route", "2026-12-01", bad) == CRoute4Me::ERR_PARAM);
    }
    for (const auto& bad : {Json::Value(), Json::Value("text"), Json::Value(1), Json::Value(true), Json::Value(Json::arrayValue)})
        CHECK(sdk.replace_route_schedule("route", bad) == CRoute4Me::ERR_PARAM_TP);
    CHECK(sdk.get_route_schedule_preview("route", "escape-failure", "2026-12-31") == CRoute4Me::ERR_CURL);
    CRoute4Me badKey("escape-failure");
    for (int operation = 0; operation < 4; ++operation) CHECK(call(badKey, operation) == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (int operation = 0; operation < 4; ++operation) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{404, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{\"data\":{}}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "[", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"data\":1,\"data\":2}", CRoute4Me::ERR_JSON}, Failure{200, "1", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = "{\"stale\":true}";
            CHECK(call(sdk, operation) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call(sdk, operation) == failure.error && transfers == before + 1);
            CHECK(!sdk.get_json_resp().isMember("stale") && sdk.get_raw_resp() == response && detached());
        }
        status = 200; response = "{}";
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
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: previous\r\nLocation: previous\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = "{\"data\":{}}";
    CHECK(sdk.get_schedule("uid") == 0 && matches("GET", "/schedules/uid"));
    CHECK(!sdk.get_json_resp().isMember("jobId"));
    // The existing list and update wrappers keep their normal response policy.
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_route_schedules() == 0 && matches("GET", "/route-schedules"));
    const Json::Value body(Json::objectValue);
    CHECK(sdk.update_schedule("uid", body) == 0 && matches("PUT", "/schedules/uid", body));
    CHECK(sdk.update_route_schedule("route", body) == 0 && matches("PUT", "/route-schedules/route", body));
    status = 200; response = "{}"; responseHeaders.clear();
    return sdk.get_route_schedule("route") == 0 && matches("GET", "/route-schedules/route");
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk) && validation(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
