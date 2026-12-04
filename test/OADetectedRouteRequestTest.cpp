#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "Detected-route check failed at line " << __LINE__ << '\n'; return false; } } while (false)
const std::string base = "https://oa.route4me.com/api/v1/audit/members/";
const std::string success = R"({"data":[{"internal_route_id":"DB6EB587CCCD470AA16F28C8887440F4","route_time":5000000000,"is_round_trip":false,"trip_distance":0.125,"extra":null},{"internal_route_id":"DB6EB587CCCD470AA16F28C8887440F4"}],"metadata":{"extra":[0,false,null]},"extension":18446744073709551615})";

Json::Value interval()
{
    Json::Value result(Json::objectValue);
    result["timestamp_from"] = Json::Int64(-5000000000LL);
    result["timestamp_to"] = std::numeric_limits<Json::UInt64>::max();
    return result;
}

bool matches(const std::string& suffix)
{
    return captured.method == "GET" && captured.payload.empty() && captured.url == base + suffix &&
        captured.headers == std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} &&
        !usedHeaderCallback && !usedMime && detached();
}

bool requests(CRoute4Me& sdk)
{
    response = success;
    auto options = interval();
    options["api_key"] = "ignored";
    const auto original = options;
    const Json::Value member(std::numeric_limits<Json::UInt64>::max());
    const auto before = transfers;
    CHECK(sdk.get_oa_detected_routes(member, options) == 0 && transfers == before + 1);
    CHECK(matches("18446744073709551615/detected-routes?api_key=key%26value&timestamp_from=-5000000000&timestamp_to=18446744073709551615"));
    CHECK(options == original && member.asUInt64() == std::numeric_limits<Json::UInt64>::max());
    CHECK(sdk.get_raw_resp() == success && sdk.get_json_resp()["data"].size() == 2);
    CHECK(sdk.get_json_resp()["data"][0]["route_time"].asUInt64() == 5000000000ULL);
    CHECK(sdk.get_json_resp()["data"][0]["trip_distance"].asDouble() == 0.125);
    CHECK(sdk.get_json_resp()["extension"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
    CHECK(sdk.get_json_resp()["metadata"]["extra"][2].isNull());
    CHECK(sdk.get_oa_detected_route(806155, "DB6EB587CCCD470AA16F28C8887440F4", options) == 0);
    CHECK(matches("806155/detected-routes/DB6EB587CCCD470AA16F28C8887440F4?api_key=key%26value&timestamp_from=-5000000000&timestamp_to=18446744073709551615"));
    CHECK(sdk.get_json_resp()["data"].isArray() && sdk.get_raw_resp() == success);
    response = R"({"data":[]})";
    CHECK(sdk.get_oa_detected_route(0, "123") == 0 && matches("0/detected-routes/123?api_key=key%26value"));
    for (const auto& id : {std::pair{"a /&+?#", "a%20%2F%26%2B%3F%23"}, std::pair{".", "%2E"},
            std::pair{"..", "%2E%2E"}, std::pair{"caf\xc3\xa9", "caf%C3%A9"}}) {
        CHECK(sdk.get_oa_detected_route(-1, id.first) == 0);
        CHECK(matches("-1/detected-routes/" + std::string(id.second) + "?api_key=key%26value"));
    }
    CHECK(sdk.get_oa_detected_route(1, std::string("x\0y", 3)) == 0 && matches("1/detected-routes/x%00y?api_key=key%26value"));
    Json::Value one(Json::objectValue);
    one["timestamp_from"] = 0;
    CHECK(sdk.get_oa_detected_route(1, "id", one) == 0 && matches("1/detected-routes/id?api_key=key%26value&timestamp_from=0"));
    one.removeMember("timestamp_from"); one["timestamp_to"] = -1;
    CHECK(sdk.get_oa_detected_route(1, "id", one) == 0 && matches("1/detected-routes/id?api_key=key%26value&timestamp_to=-1"));
    options["timestamp_from"] = 10; options["timestamp_to"] = 0;
    CHECK(sdk.get_oa_detected_routes(1, options) == 0 && matches("1/detected-routes?api_key=key%26value&timestamp_from=10&timestamp_to=0"));
    return sdk.get_json_resp()["data"].empty();
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    const auto options = interval();
    for (const auto& bad : {Json::Value(), Json::Value(true), Json::Value(1.0), Json::Value("1"),
            Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
        CHECK(sdk.get_oa_detected_routes(bad, options) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
        CHECK(sdk.get_oa_detected_route(bad, "id") == CRoute4Me::ERR_PARAM_TP);
        auto badOptions = options;
        badOptions["timestamp_from"] = bad;
        CHECK(sdk.get_oa_detected_routes(1, badOptions) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.get_oa_detected_route(1, "id", badOptions) == CRoute4Me::ERR_PARAM_TP);
        badOptions = options; badOptions["timestamp_to"] = bad;
        CHECK(sdk.get_oa_detected_routes(1, badOptions) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.get_oa_detected_route(1, "id", badOptions) == CRoute4Me::ERR_PARAM_TP);
        if (!bad.isObject()) {
            CHECK(sdk.get_oa_detected_routes(1, bad) == CRoute4Me::ERR_PARAM_TP);
            CHECK(sdk.get_oa_detected_route(1, "id", bad) == CRoute4Me::ERR_PARAM_TP);
        }
    }
    CHECK(sdk.get_oa_detected_routes(1, Json::Value(Json::objectValue)) == CRoute4Me::ERR_PARAM);
    for (const char* name : {"timestamp_from", "timestamp_to"}) {
        auto missing = options; missing.removeMember(name);
        CHECK(sdk.get_oa_detected_routes(1, missing) == CRoute4Me::ERR_PARAM);
    }
    auto unknown = options; unknown["auth_token"] = "not-forwarded";
    CHECK(sdk.get_oa_detected_routes(1, unknown) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_oa_detected_route(1, "id", unknown) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_oa_detected_route(1, "") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_oa_detected_route(1, "escape-failure") == CRoute4Me::ERR_CURL);
    CRoute4Me missingKey(""), badKey("escape-failure");
    CHECK(missingKey.get_oa_detected_routes(1, options) == CRoute4Me::ERR_PARAM);
    CHECK(missingKey.get_oa_detected_route(1, "id") == CRoute4Me::ERR_PARAM);
    CHECK(badKey.get_oa_detected_routes(1, options) == CRoute4Me::ERR_CURL);
    CHECK(badKey.get_oa_detected_route(1, "id") == CRoute4Me::ERR_CURL);
    return transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (bool single : {false, true}) {
        auto call = [&] { return single ? sdk.get_oa_detected_route(1, "id") : sdk.get_oa_detected_routes(1, interval()); };
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{404, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"data\":[],\"data\":[]}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API},
                Failure{200, "[]", CRoute4Me::ERR_JSON}, Failure{200, "{}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"data\":null}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"data\":{}}", CRoute4Me::ERR_JSON}}) {
            status = 200; response = success;
            CHECK(call() == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call() == failure.error && transfers == before + 1 && detached());
            CHECK(sdk.get_raw_resp() == response && (!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("extension")));
            if (failure.http == 200 && response == "{}") CHECK(sdk.get_json_resp().isObject() && sdk.get_json_resp().empty());
        }
        status = 200; response = success;
        transferResult = CURLE_RECV_ERROR;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK; failInfo = true;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false; failSetopt = true;
        const auto before = transfers;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call() == 0 && detached());
    }
    status = 202; response.clear(); responseHeaders = "HTTP/1.1 202 Accepted\r\nx-job-id: old-job\r\nLocation: /old-job\r\n\r\n";
    Json::Value ids(Json::arrayValue); ids.append(1);
    CHECK(sdk.remove_address_book_contacts_by_ids_v5(ids) == 0 && usedHeaderCallback && detached());
    status = 200; response = success; responseHeaders.clear();
    CHECK(sdk.get_oa_detected_route(1, "id") == 0 && matches("1/detected-routes/id?api_key=key%26value"));
    CHECK(!sdk.get_json_resp().isMember("jobId") && !sdk.get_json_resp().isMember("location"));
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/user.php?api_key=key%26value");
    response = R"({"data":[]})";
    CHECK(sdk.get_oa_api_keys("synthetic-session") == 0 && captured.headers.back() == "x-auth-token: synthetic-session");
    CHECK(sdk.get_oa_detected_routes(1, interval()) == 0);
    return matches("1/detected-routes?api_key=key%26value&timestamp_from=-5000000000&timestamp_to=18446744073709551615");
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
