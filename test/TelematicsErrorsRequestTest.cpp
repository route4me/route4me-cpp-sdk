#include "SimulatedCurl.h"
#include <iostream>
#include <route4me.h>

namespace {
bool check(CRoute4Me& sdk)
{
    using namespace simulated_curl;
    const char* token = "fixture &+";
    const auto before = transfers;
    if (sdk.get_telematics_errors(nullptr, 1, 10) != CRoute4Me::ERR_PARAM ||
        sdk.get_telematics_errors("", 1, 10) != CRoute4Me::ERR_PARAM ||
        sdk.get_telematics_errors(token, 0, 10) != CRoute4Me::ERR_PARAM ||
        sdk.get_telematics_errors(token, 1, -1) != CRoute4Me::ERR_PARAM || transfers != before)
        return false;
    response = R"({"current_page":2,"total":40,"data":[{"message":"sample"}],"extension":null})";
    if (sdk.get_telematics_errors(token, 2, 25) != 0 || !detached() ||
        captured.url != "https://production-api-telematics.route4me.com/api/errors?api_token=fixture%20%26%2B&limit=25&page=2" ||
        captured.method != "GET" || !captured.payload.empty() || sdk.get_raw_resp() != response ||
        sdk.get_json_resp()["data"][0]["message"] != "sample" || sdk.get_json_resp()["total"] != 40 ||
        !sdk.get_json_resp().isMember("extension"))
        return false;
    for (const char* invalid : {"[]", "{}", R"({"data":null})", "invalid JSON"}) {
        response = invalid;
        if (sdk.get_telematics_errors(token, 1, 25) != CRoute4Me::ERR_JSON || !detached())
            return false;
    }
    status = 403;
    response = "{}";
    if (sdk.get_telematics_errors(token, 1, 25) != CRoute4Me::ERR_HTTP || !detached())
        return false;
    status = 200;
    response = R"({"data":[],"next_page_url":null})";
    return sdk.get_telematics_errors(token, 1, 25) == 0 && sdk.get_json_resp()["data"].empty() && detached();
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("");
        passed = check(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Telematics error page check failed\n";
    return passed ? 0 : 1;
}
