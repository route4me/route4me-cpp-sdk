#include "SimulatedCurl.h"

#include <iostream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "System algorithms check failed at line " << __LINE__ << '\n'; return false; } } while (false)

bool matches()
{
    return captured.method == "GET" && captured.payload.empty() &&
        captured.url == "https://oa.route4me.com/api/v1/algos/?api_key=key%26%2F%2B%3F" &&
        captured.headers == std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} &&
        !usedHeaderCallback && !usedMime && detached();
}

bool check(CRoute4Me& sdk)
{
    response = R"({"data":[{"algo_id":"synthetic-id","algo_name":"fixture","algo_params":{"precision":0.125,"extension":null},"created_at":5000000000,"detection_type":2}],"metadata":{"total":1},"extension":null})";
    auto before = transfers;
    CHECK(sdk.get_oa_system_algos() == 0 && transfers == before + 1 && matches());
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["data"][0]["created_at"].asUInt64() == 5000000000ULL);
    CHECK(sdk.get_json_resp()["data"][0]["algo_params"]["precision"].asDouble() == 0.125);
    CHECK(sdk.get_json_resp()["data"][0]["algo_params"].isMember("extension") && sdk.get_json_resp().isMember("extension"));
    CHECK(sdk.get_json_resp()["metadata"]["total"] == 1);
    response = R"({"data":[],"links":{"next":"https://example.invalid/next"}})";
    before = transfers;
    CHECK(sdk.get_oa_system_algos() == 0 && transfers == before + 1 && matches() && sdk.get_json_resp()["data"].empty());
    CHECK(sdk.get_json_resp()["links"]["next"] == "https://example.invalid/next");

    before = transfers;
    CRoute4Me missingKey("");
    CHECK(missingKey.get_oa_system_algos() == CRoute4Me::ERR_PARAM && missingKey.get_json_resp().isNull() && missingKey.get_raw_resp().empty());
    CRoute4Me badKey("escape-failure");
    CHECK(badKey.get_oa_system_algos() == CRoute4Me::ERR_CURL && transfers == before && detached());

    struct Failure { long http; const char* body; int error; };
    for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{403, "{}", CRoute4Me::ERR_HTTP},
            Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
            Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
            Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
            Failure{200, "{\"data\":[],\"data\":[]}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API},
            Failure{200, "[]", CRoute4Me::ERR_JSON}, Failure{200, "{}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"data\":null}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"data\":{}}", CRoute4Me::ERR_JSON}}) {
        response = R"({"data":[],"stale":true})"; status = 200;
        CHECK(sdk.get_oa_system_algos() == 0);
        status = failure.http; response = failure.body; before = transfers;
        CHECK(sdk.get_oa_system_algos() == failure.error && transfers == before + 1 && matches());
        CHECK(sdk.get_raw_resp() == response);
        CHECK(!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("stale"));
        if (failure.http == 200 && response == "{}")
            CHECK(sdk.get_json_resp().isObject() && sdk.get_json_resp().empty());
    }
    status = 200; response = R"({"data":[]})";
    transferResult = CURLE_RECV_ERROR;
    CHECK(sdk.get_oa_system_algos() == CRoute4Me::ERR_CURL_RESP && detached());
    transferResult = CURLE_OK;
    failInfo = true;
    CHECK(sdk.get_oa_system_algos() == CRoute4Me::ERR_CURL_RESP && detached());
    failInfo = false;
    failSetopt = true; before = transfers;
    CHECK(sdk.get_oa_system_algos() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
    failSetopt = false;
    CHECK(sdk.get_oa_system_algos() == 0 && matches());

    // OA administrator credentials stay scoped to their own operation.
    CHECK(sdk.get_oa_api_keys("synthetic-session") == 0 && !usedVerbose && detached());
    CHECK(captured.headers.back() == "x-auth-token: synthetic-session");
    CHECK(sdk.get_oa_system_algos() == 0 && matches() && usedVerbose);
    CHECK(sdk.get_subusers() == 0 && captured.method == "GET" && captured.headers.empty() && captured.payload.empty() && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/user.php?api_key=key%26%2F%2B%3F");
    return sdk.get_oa_system_algos() == 0 && matches();
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&/+?", true);
        passed = check(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
