#include "SimulatedCurl.h"
#include <iostream>
#include <limits>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(x) do { if (!(x)) { std::cerr << "OA route-data check failed at line " << __LINE__ << ": " << #x << '\n'; return false; } } while (false)
using Read = int (CRoute4Me::*)(const std::string&);
const Read reads[] = {&CRoute4Me::get_oa_route_data, &CRoute4Me::get_oa_actual_route_data, &CRoute4Me::get_oa_combined_route_data};
const char* paths[] = {"", "actual/", "combined/"};
const char* replies[] = {
    R"({"route_id":"planned","directions":[{"steps":[{"maneuverPoint":{"lat":-33.25,"lng":151.5}}]}],"addresses":[{"route_destination_id":18446744073709551615}],"extension":null})",
    R"({"addresses":[{"custom_fields":{"signals_count":5000000000,"is_depot_stop":"False"}}],"vehicle":{"vehicle_id":"001","latitude":-33.25,"longitude":151.5},"raw_track":[{"timestamp":5000000000},{"timestamp":5000000000}],"trip_costs":26.66,"path":"compressed/+?","links":{"analyzed_route_id":"https://example.invalid/track.json.gz"}})",
    R"({"data":{"vehicle":{"vehicle_id":"001"},"depots":[{"depot":[-33.25,151.5],"source_created_timestamp":null}],"routes":{"0":{"addresses":[]},"100":{"path":"compressed/+?"}},"savings":{"0":{"100":{"trip_time":5000000000}}}},"metadata":{"links":{"0":"https://example.invalid/route.json.gz"},"origin_route_id":"planned","analyzed_route_id":"actual","is_round_trip":false,"is_eligible":true},"extension":null})"
};

bool matches(int operation, const std::string& encoded)
{
    CHECK(captured.method == "GET" && captured.payload.empty());
    CHECK(captured.url == std::string("https://oa.route4me.com/api/v1/route-data-proxy/") + paths[operation] + encoded + "?api_key=key%26value");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    return true;
}

bool requests(CRoute4Me& sdk)
{
    for (int op = 0; op < 3; ++op) {
        for (const auto& id : {std::pair<std::string, std::string>{"001", "001"},
                {"id /&+?#%", "id%20%2F%26%2B%3F%23%25"}, {".", "%2E"}, {"..", "%2E%2E"},
                {"caf\xc3\xa9", "caf%C3%A9"}, {std::string("a\0b", 3), "a%00b"},
                {"18446744073709551615", "18446744073709551615"}}) {
            response = replies[op];
            const auto before = transfers;
            CHECK((sdk.*reads[op])(id.first) == 0 && transfers == before + 1 && matches(op, id.second));
            CHECK(sdk.get_raw_resp() == response);
            if (op == 0) CHECK(sdk.get_json_resp()["addresses"][0]["route_destination_id"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
            if (op == 1) {
                CHECK(sdk.get_json_resp()["raw_track"].size() == 2);
                CHECK(sdk.get_json_resp()["raw_track"][0]["timestamp"].asUInt64() == 5000000000ULL);
                CHECK(sdk.get_json_resp()["vehicle"]["latitude"].asDouble() == -33.25);
            }
            if (op == 2) {
                CHECK(sdk.get_json_resp()["metadata"]["links"]["0"] == "https://example.invalid/route.json.gz");
                CHECK(sdk.get_json_resp()["data"]["depots"][0]["source_created_timestamp"].isNull());
                CHECK(sdk.get_json_resp()["data"]["routes"].isMember("100"));
            }
        }
        response = "{}";
        CHECK((sdk.*reads[op])("id") == 0 && sdk.get_json_resp().empty() && matches(op, "id"));
    }
    // These schema properties are optional; do not synthesize the missing one.
    response = "{\"data\":{}}";
    CHECK(sdk.get_oa_combined_route_data("id") == 0 && !sdk.get_json_resp().isMember("metadata"));
    response = "{\"metadata\":{}}";
    CHECK(sdk.get_oa_combined_route_data("id") == 0 && !sdk.get_json_resp().isMember("data"));
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    CRoute4Me noKey(""), badKey("escape-failure");
    for (const auto read : reads) {
        CHECK((sdk.*read)("") == CRoute4Me::ERR_PARAM);
        CHECK((sdk.*read)("escape-failure") == CRoute4Me::ERR_CURL);
        CHECK((noKey.*read)("id") == CRoute4Me::ERR_PARAM);
        CHECK((badKey.*read)("id") == CRoute4Me::ERR_CURL);
    }
    return transfers == before && detached() && sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (int op = 0; op < 3; ++op) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{404, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"x\":1,\"x\":2}", CRoute4Me::ERR_JSON}, Failure{200, "[]", CRoute4Me::ERR_JSON},
                Failure{200, "null", CRoute4Me::ERR_JSON}, Failure{200, "1", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"],\"detail\":\"retained\"}", CRoute4Me::ERR_API}}) {
            status = 200; response = "{\"stale\":true}";
            CHECK((sdk.*reads[op])("id") == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK((sdk.*reads[op])("id") == failure.error && transfers == before + 1 && detached());
            CHECK(sdk.get_raw_resp() == response && (!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("stale")));
        }
        CHECK(sdk.get_json_resp()["detail"] == "retained");
        status = 200; response = replies[op];
        transferResult = CURLE_RECV_ERROR;
        CHECK((sdk.*reads[op])("id") == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK((sdk.*reads[op])("id") == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        CHECK((sdk.*reads[op])("id") == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK((sdk.*reads[op])("id") == 0 && matches(op, "id"));
    }
    for (const char* invalid : {"{\"data\":null}", "{\"data\":[]}", "{\"metadata\":1}", "{\"metadata\":[]}"}) {
        response = invalid;
        CHECK(sdk.get_oa_combined_route_data("id") == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response);
    }
    response = "{\"data\":[]}";
    CHECK(sdk.get_oa_api_keys("synthetic-session") == 0 && captured.headers.back() == "x-auth-token: synthetic-session" && !usedVerbose);
    response = replies[0];
    CHECK(sdk.get_oa_route_data("id") == 0 && matches(0, "id") && usedVerbose);
    Json::Value ids(Json::arrayValue); ids.append("vehicle");
    status = 202; response.clear(); responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = replies[1];
    CHECK(sdk.get_oa_actual_route_data("id") == 0 && matches(1, "id") && !sdk.get_json_resp().isMember("jobId"));
    status = 204; response.clear();
    CHECK(sdk.delete_customer_v5("id") == 0);
    CHECK(sdk.get_oa_route_data("id") == CRoute4Me::ERR_CURL_EMPTY);
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && detached());
    status = 200; response = replies[2]; responseHeaders.clear();
    return sdk.get_oa_combined_route_data("id") == 0 && matches(2, "id");
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value", true);
        passed = requests(sdk) && validation(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
