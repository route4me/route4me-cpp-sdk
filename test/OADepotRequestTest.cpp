#include "SimulatedCurl.h"

#include <iostream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "OA depot check failed at line " << __LINE__ << '\n'; return false; } } while (false)
const std::string base = "https://oa.route4me.com/api/v1/depot/";

bool matches(const std::string& suffix)
{
    return captured.method == "GET" && captured.payload.empty() && captured.url == base + suffix &&
        captured.headers == std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} &&
        !usedHeaderCallback && !usedMime && detached();
}

bool requests(CRoute4Me& sdk)
{
    response = R"({"data":[{"detected_depot_id":5000000000,"depot":[42.25,-73.5],"polygon":[[42.25,-73.5],[42.5,-73.75]],"metadata":{"algo_params":{"precision":0.125},"extra":null}}],"extension":true})";
    auto before = transfers;
    const std::string member = "0005000000000", algo = "caf\xc3\xa9 /&+?";
    CHECK(sdk.get_oa_depots(member, algo) == 0 && transfers == before + 1);
    CHECK(matches("?algo_id=caf%C3%A9%20%2F%26%2B%3F&api_key=key%26value&member_id=0005000000000"));
    CHECK(member == "0005000000000" && algo == "caf\xc3\xa9 /&+?" && sdk.get_raw_resp() == response);
    CHECK(sdk.get_json_resp()["data"][0]["detected_depot_id"].asUInt64() == 5000000000ULL);
    CHECK(sdk.get_json_resp()["data"][0]["depot"][1].asDouble() == -73.5);
    CHECK(sdk.get_json_resp()["data"][0]["metadata"].isMember("extra") && sdk.get_json_resp()["extension"] == true);
    response = R"({"data":[]})";
    CHECK(sdk.get_oa_depots("1") == 0 && matches("?api_key=key%26value&member_id=1") && sdk.get_json_resp()["data"].empty());
    CHECK(sdk.get_oa_depots("1", "") == 0 && matches("?api_key=key%26value&member_id=1"));
    CHECK(sdk.get_oa_depots(std::string("m\0n", 3)) == 0 && matches("?api_key=key%26value&member_id=m%00n"));
    CHECK(sdk.get_oa_depots("m /&+?") == 0 && matches("?api_key=key%26value&member_id=m%20%2F%26%2B%3F"));
    response = R"({"data":{"detected_depot_id":"id","depot":[-33.25,151.5],"polygon":[],"probability":0.75,"source_created_timestamp":"5000000000"},"metadata":{"algo_name":"fixture","algo_params":{"precision":0.125}},"extension":null})";
    for (const auto& id : {std::pair{"id", "id"}, std::pair{"a /&+?#", "a%20%2F%26%2B%3F%23"},
            std::pair{".", "%2E"}, std::pair{"..", "%2E%2E"}, std::pair{"caf\xc3\xa9", "caf%C3%A9"}}) {
        before = transfers;
        CHECK(sdk.get_oa_depot(id.first) == 0 && transfers == before + 1 && matches(std::string(id.second) + "?api_key=key%26value"));
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["data"]["depot"][0].asDouble() == -33.25);
        CHECK(sdk.get_json_resp()["metadata"]["algo_params"]["precision"].asDouble() == 0.125 && sdk.get_json_resp().isMember("extension"));
    }
    return sdk.get_oa_depot(std::string("x\0y", 3)) == 0 && matches("x%00y?api_key=key%26value");
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    CHECK(sdk.get_oa_depots("") == CRoute4Me::ERR_PARAM && sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    CHECK(sdk.get_oa_depot("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_oa_depots("escape-failure") == CRoute4Me::ERR_CURL);
    CHECK(sdk.get_oa_depots("1", "escape-failure") == CRoute4Me::ERR_CURL);
    CHECK(sdk.get_oa_depot("escape-failure") == CRoute4Me::ERR_CURL);
    CRoute4Me missingKey(""), badKey("escape-failure");
    CHECK(missingKey.get_oa_depots("1") == CRoute4Me::ERR_PARAM && missingKey.get_oa_depot("id") == CRoute4Me::ERR_PARAM);
    CHECK(badKey.get_oa_depots("1") == CRoute4Me::ERR_CURL && badKey.get_oa_depot("id") == CRoute4Me::ERR_CURL);
    return transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (bool single : {false, true}) {
        auto call = [&] { return single ? sdk.get_oa_depot("id") : sdk.get_oa_depots("1"); };
        const std::string success = single ? R"({"data":{},"stale":true})" : R"({"data":[],"stale":true})";
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{404, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"data\":[],\"data\":[]}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API},
                Failure{200, "[]", CRoute4Me::ERR_JSON}, Failure{200, "{}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"data\":null}", CRoute4Me::ERR_JSON},
                Failure{200, single ? "{\"data\":[]}" : "{\"data\":{}}", CRoute4Me::ERR_JSON}}) {
            status = 200; response = success;
            CHECK(call() == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call() == failure.error && transfers == before + 1 && detached());
            CHECK(sdk.get_raw_resp() == response && (!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("stale")));
            if (failure.http == 200 && response == "{}") CHECK(sdk.get_json_resp().isObject() && sdk.get_json_resp().empty());
        }
        status = 200; response = success;
        transferResult = CURLE_RECV_ERROR;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call() == 0 && detached());
    }
    response = R"({"data":[]})";
    CHECK(sdk.get_oa_api_keys("synthetic-session") == 0 && captured.headers.back() == "x-auth-token: synthetic-session" && !usedVerbose);
    CHECK(sdk.get_oa_depots("1") == 0 && matches("?api_key=key%26value&member_id=1") && usedVerbose);
    response = R"({"data":{},"metadata":{"extension":null}})";
    CHECK(sdk.get_oa_depot("id") == 0 && matches("id?api_key=key%26value"));
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/user.php?api_key=key%26value");
    response = R"({"data":[]})";
    CHECK(sdk.get_oa_system_algos() == 0 && captured.url == "https://oa.route4me.com/api/v1/algos/?api_key=key%26value");
    return sdk.get_oa_depots("1") == 0 && matches("?api_key=key%26value&member_id=1");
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
