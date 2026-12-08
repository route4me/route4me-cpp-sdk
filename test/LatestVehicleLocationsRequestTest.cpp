#include "SimulatedCurl.h"
#include <iostream>
#include <string>
#include <vector>
#include <route4me.h>

namespace {
using namespace simulated_curl;
const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/vehicles/location";
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)

bool requests(CRoute4Me& sdk)
{
    const std::string url = endpoint + "?api_key=key%26value";
    response = R"({"data":[]})";
    auto before = transfers;
    CHECK(sdk.get_latest_vehicle_locations_v5() == 0 && transfers == before + 1);
    CHECK(captured.url == url && captured.method == "GET" && captured.payload.empty());
    CHECK(!usedVerbose && !usedMime && !usedHeaderCallback && detached());
    CHECK(sdk.get_json_resp()["data"].isArray() && sdk.get_json_resp()["data"].empty());

    const std::vector<std::string> ids = {"van /&+?#", std::string("caf\xc3\xa9\0x", 7), "van /&+?#"};
    response = R"({"data":[{"vehicle_id":"example","activity_timestamp":5000000000,"lat":12.5,"lng":-45}],"extra":{"source":"test"}})";
    status = 206;
    before = transfers;
    CHECK(sdk.get_latest_vehicle_locations_v5(ids) == 0 && transfers == before + 1);
    CHECK(captured.url == url + "&ids%5B%5D=van%20%2F%26%2B%3F%23&ids%5B%5D=caf%C3%A9%00x&ids%5B%5D=van%20%2F%26%2B%3F%23");
    CHECK(captured.method == "GET" && captured.payload.empty() && !usedVerbose && detached());
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["extra"]["source"] == "test");
    CHECK(sdk.get_json_resp()["data"][0]["activity_timestamp"].asInt64() == 5000000000LL);
    return true;
}

bool validationAndFailures(CRoute4Me& sdk)
{
    const auto before = transfers;
    CRoute4Me noKey("");
    CHECK(noKey.get_latest_vehicle_locations_v5({"id"}) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_latest_vehicle_locations_v5({"valid", ""}) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    CHECK(sdk.get_latest_vehicle_locations_v5({"valid", "escape-failure"}) == CRoute4Me::ERR_CURL);
    CRoute4Me badKey("escape-failure");
    CHECK(badKey.get_latest_vehicle_locations_v5() == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());

    struct Failure { long http; const char* body; int code; };
    for (const auto& failure : {
            Failure{303, R"({"data":[]})", CRoute4Me::ERR_HTTP},
            Failure{503, R"({"data":[]})", CRoute4Me::ERR_HTTP},
            Failure{200, "[]", CRoute4Me::ERR_JSON},
            Failure{200, "{}", CRoute4Me::ERR_JSON},
            Failure{200, R"({"data":{}})", CRoute4Me::ERR_JSON},
            Failure{200, R"({"data":[]} trailing)", CRoute4Me::ERR_JSON},
            Failure{200, R"({"data":[],"data":[]})", CRoute4Me::ERR_JSON},
            Failure{200, R"({"errors":["unavailable"]})", CRoute4Me::ERR_API}}) {
        status = failure.http;
        response = failure.body;
        const auto previous = transfers;
        CHECK(sdk.get_latest_vehicle_locations_v5({"one"}) == failure.code);
        CHECK(transfers == previous + 1 && sdk.get_raw_resp() == response && !usedVerbose && detached());
    }
    status = 200;
    response = R"({"data":[],"recovered":true})";
    CHECK(sdk.get_latest_vehicle_locations_v5() == 0 && sdk.get_json_resp()["recovered"] == true);
    CHECK(captured.url == endpoint + "?api_key=key%26value" && !usedVerbose && detached());
    return true;
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value", true);
        passed = requests(sdk) && validationAndFailures(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
