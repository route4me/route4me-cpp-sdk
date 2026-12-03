// Compile this consumer with the immutable public headers from before #153.
#include <route4me.h>
#include "OfflineTransport.h"

#include <iostream>

int main()
{
    CRoute4Me::init();
    bool passed = true;
    {
        CRoute4Me sdk("compatibility-test");
        Json::Value filters(Json::objectValue);
        filters["limit"] = 10;
        filters["offset"] = 0;
        filters["query"] = "Main Street & caf\xC3\xA9";
        filters["route_path_output"] = CRoute4Me::Points;
        const std::string url = std::string(CRoute4Me::R4_API_HOST) +
            "?api_key=compatibility-test&limit=10&offset=0&query=Main%20Street%20%26%20caf%C3%A9&route_path_output=Points";
        const std::string response = "{\"routes\":[{\"route_id\":\"fixture-route\",\"stops\":2}]}";
        expectRequest(url, response);
        passed &= sdk.get_route_q(filters) == 0;
        passed &= requestCompleted() && sdk.get_err_code() == 0;
        passed &= sdk.get_raw_resp() == response;
        const Json::Value& routes = sdk.get_json_resp()["routes"];
        passed &= routes.isArray() && routes.size() == 1;
        if (routes.isArray() && routes.size() == 1) {
            passed &= routes[0]["route_id"].asString() == "fixture-route";
            passed &= routes[0]["stops"].asInt() == 2;
        }
        passed &= filters["limit"].asInt() == 10 && filters["offset"].asInt() == 0;

        // Reuse the old consumer's stack-allocated SDK object and inline result
        // accessors after an error, then after another successful request.
        expectRequest(url, "invalid JSON");
        passed &= sdk.get_route_q(filters) == CRoute4Me::ERR_JSON;
        passed &= requestCompleted() && sdk.get_err_code() == CRoute4Me::ERR_JSON;
        passed &= !sdk.get_err_msg().empty() && sdk.get_json_resp().isNull();
        expectRequest(url, response);
        passed &= sdk.get_route_q(filters) == 0;
        passed &= requestCompleted() && sdk.get_err_code() == 0 && sdk.get_raw_resp() == response;
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Existing consumer compatibility check failed\n";
    return passed ? 0 : 1;
}
