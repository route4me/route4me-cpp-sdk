#include "SimulatedCurl.h"
#include <iostream>
#include <route4me.h>

namespace {
bool check(CRoute4Me& sdk)
{
    using namespace simulated_curl;
    const std::string url = "https://wh.route4me.com/modules/api/v5.0/route-export/r%20%2F%26/export?api_key=key%26value";
    response = std::string("A\0B\r\n", 5);
    if (sdk.export_route_v5("r /&") != 0 || captured.method != "POST" || captured.url != url ||
        captured.payload != "format=csv&all_custom_fields=True" || !captured.headers.empty() ||
        sdk.get_raw_resp() != response || !sdk.get_json_resp().isNull() || !detached() || usedMime)
        return false;
    const std::vector<std::string> columns = {"street & name", "id", "id"};
    if (sdk.export_route_v5("..", "x+y", false, columns) != 0 ||
        captured.url != "https://wh.route4me.com/modules/api/v5.0/route-export/%2E%2E/export?api_key=key%26value" ||
        captured.payload != "format=x%2By&all_custom_fields=False&columns=street%20%26%20name&columns=id&columns=id")
        return false;
    const auto before = transfers;
    if (sdk.export_route_v5("") != CRoute4Me::ERR_PARAM || sdk.export_route_v5("id", "") != CRoute4Me::ERR_PARAM ||
        sdk.export_route_v5("id", "csv", true, {"escape-failure"}) != CRoute4Me::ERR_CURL || transfers != before)
        return false;
    status = 406;
    response = "Invalid format";
    if (sdk.export_route_v5("id") != CRoute4Me::ERR_HTTP || sdk.get_raw_resp() != response || !detached())
        return false;
    status = 200;
    response.clear();
    return sdk.export_route_v5("id") == 0 && sdk.get_raw_resp().empty() && detached();
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = check(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Route export request check failed\n";
    return passed ? 0 : 1;
}
