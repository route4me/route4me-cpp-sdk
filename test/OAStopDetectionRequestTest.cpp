#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
bool check(CRoute4Me& sdk)
{
    using namespace simulated_curl;
    Json::Value point(Json::arrayValue);
    point.append(0.25);
    point.append(-0.5);
    point.append(5);
    point.append(Json::Int64(5000000000LL));
    Json::Value data(Json::objectValue);
    data["trace"].append(point);
    data["trace"].append(point);
    data["max_distance"] = 30;
    data["vehicle_median_int"] = 60;
    data["extra"] = Json::Value();
    const auto original = data;
    response = R"({"stops":[{"index":1,"stop_duration":25}],"extra":false})";
    if (sdk.detect_oa_stops(data) != 0 || data != original || captured.method != "POST" ||
        captured.url != "https://oa.route4me.com/api/v1/stops/detect?api_key=key%26value" ||
        captured.headers != std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} ||
        sdk.get_json_resp()["stops"][0]["stop_duration"] != 25 || sdk.get_json_resp()["extra"] != false || !detached())
        return false;
    std::istringstream input(captured.payload);
    Json::Value sent;
    std::string errors;
    if (!Json::parseFromStream(Json::CharReaderBuilder(), input, &sent, &errors) || sent != original)
        return false;
    const auto before = transfers;
    if (sdk.detect_oa_stops(Json::Value(Json::arrayValue)) != CRoute4Me::ERR_PARAM_TP || transfers != before)
        return false;
    for (const char* invalid : {"[]", "{}", R"({"stops":null})"}) {
        response = invalid;
        if (sdk.detect_oa_stops(data) != CRoute4Me::ERR_JSON || !detached()) return false;
    }
    status = 403;
    if (sdk.detect_oa_stops(data) != CRoute4Me::ERR_HTTP || !detached()) return false;
    status = 200;
    response = R"({"stops":[]})";
    return sdk.detect_oa_stops(data) == 0 && sdk.get_json_resp()["stops"].empty() && detached();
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
        std::cerr << "OA stop detection request check failed\n";
    return passed ? 0 : 1;
}
