#include "SimulatedCurl.h"

#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "OA request check failed at line " << __LINE__ << '\n'; return false; } } while (false)

bool check(CRoute4Me& sdk)
{
    const std::string base = "https://oa.route4me.com/api/v1/api_keys";
    const std::vector<std::string> headers{"Content-Type: application/json", "Accept: application/json", "x-auth-token: fixture"};
    response = R"({"data":[{"id":"one"}],"metadata":{"total":1}})";
    const auto before = transfers;
    CHECK(sdk.get_oa_api_keys("fixture", 0, 10) == 0 && captured.url == base + "?limit=10&offset=0");
    CHECK(captured.method == "GET" && captured.payload.empty() && captured.headers == headers && !usedVerbose && detached());
    CHECK(sdk.get_json_resp()["metadata"]["total"] == 1);
    CHECK(sdk.get_oa_api_keys("fixture") == 0 && captured.url == base && !usedVerbose);
    response = R"({"data":{"id":"new","extension":null}})";
    CHECK(sdk.create_oa_api_key("fixture", "user/001") == 0 && captured.method == "POST" && captured.url == base);
    CHECK(captured.headers == headers && !usedVerbose && detached() && transfers == before + 3);
    Json::Value body;
    Json::CharReaderBuilder reader;
    std::string errors;
    std::istringstream stream(captured.payload);
    CHECK(Json::parseFromStream(reader, stream, &body, &errors) && body.size() == 1 && body["user_id"] == "user/001");
    CHECK(sdk.get_json_resp()["data"].isMember("extension"));
    CHECK(sdk.create_oa_api_key("fixture", "") == CRoute4Me::ERR_PARAM && sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    CHECK(sdk.get_oa_api_keys("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_oa_api_keys(std::string("x\0y", 3)) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_oa_api_keys("fixture\r") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_oa_api_keys("fixture\n") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_oa_api_keys("fixture", -2, 10) == CRoute4Me::ERR_PARAM && transfers == before + 3);
    status = 403;
    CHECK(sdk.create_oa_api_key("fixture", "u") == CRoute4Me::ERR_HTTP && transfers == before + 4 && detached());
    status = 200;
    response = R"({"data":[]})";
    CHECK(sdk.create_oa_api_key("fixture", "u") == CRoute4Me::ERR_JSON && transfers == before + 5);
    CHECK(sdk.get_oa_api_keys("fixture", -1, 0) == 0 && captured.url == base + "?limit=0");
    auto ordinaryRequest = [&] {
        return sdk.get_oa_vendors() == 0 && captured.url == "https://oa.route4me.com/api/v1/vendors?api_key=ordinary" &&
            captured.headers == std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} &&
            usedVerbose && detached();
    };
    status = 302;
    const auto beforeRedirect = transfers;
    CHECK(sdk.get_oa_api_keys("fixture") == CRoute4Me::ERR_HTTP && transfers == beforeRedirect + 1);
    status = 200;
    CHECK(ordinaryRequest());
    transferResult = CURLE_RECV_ERROR;
    CHECK(sdk.get_oa_api_keys("fixture") == CRoute4Me::ERR_CURL_RESP && detached());
    transferResult = CURLE_OK;
    CHECK(ordinaryRequest());
    failInfo = true;
    CHECK(sdk.get_oa_api_keys("fixture") == CRoute4Me::ERR_CURL_RESP && detached());
    failInfo = false;
    CHECK(ordinaryRequest());
    failSetopt = true;
    const auto beforeSetupFailure = transfers;
    CHECK(sdk.get_oa_api_keys("fixture") == CRoute4Me::ERR_CURL_RESP && transfers == beforeSetupFailure && detached());
    failSetopt = false;
    CHECK(ordinaryRequest());
    CHECK(sdk.get_oa_api_keys("fixture", 5) == 0 && captured.url == base + "?offset=5" && !usedVerbose && detached());
    return true;
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("ordinary", true);
        passed = check(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
