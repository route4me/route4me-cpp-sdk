#include "SimulatedCurl.h"
#include <iostream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "OA statistics check failed at line " << __LINE__ << '\n'; return false; } } while (false)
bool check(CRoute4Me& sdk)
{
    using Read = int (CRoute4Me::*)(Json::Int64, Json::Int64, const Json::Value&);
    struct Resource { const char* path; Read read; };
    const Resource resources[] = {
        {"gps-track/received", &CRoute4Me::get_oa_gps_track_statistics},
        {"analysis-session/created", &CRoute4Me::get_oa_analysis_session_statistics},
        {"depot/detected", &CRoute4Me::get_oa_depot_detection_statistics},
        {"route/created", &CRoute4Me::get_oa_route_creation_statistics},
        {"route-destination/created", &CRoute4Me::get_oa_route_destination_statistics},
        {"stop/detected", &CRoute4Me::get_oa_stop_detection_statistics},
        {"telematic-connection/created", &CRoute4Me::get_oa_telematics_connection_statistics},
    };
    const std::string base = "https://oa.route4me.com/api/v1/statistics/";
    Json::Value filters(Json::objectValue);
    filters["filter_name"] = "device_id";
    filters["filter_value"] = "a /&";
    filters["group_period"] = "1h";
    const auto original = filters;
    response = R"({"data":[{"counter":5000000000}],"ext":null})";
    for (const auto& resource : resources) {
        CHECK((sdk.*resource.read)(-1, 6000000000LL, filters) == 0);
        CHECK(captured.url == base + resource.path +
              "/count-grouped?api_key=a%26b&filter_name=device_id&filter_value=a%20%2F%26&from_ts=-1&group_period=1h&trim_ts=6000000000");
        CHECK(captured.method == "GET" && captured.payload.empty() && filters == original && detached());
        CHECK(sdk.get_json_resp()["data"][0]["counter"].asInt64() == 5000000000LL && sdk.get_json_resp().isMember("ext"));
    }
    response = R"({"data":[],"next_filters":{"group_period":"6h"}})";
    CHECK(sdk.get_oa_gps_track_statistics(1, 2) == 0);
    CHECK(sdk.get_oa_gps_track_statistics(1, 2, sdk.get_json_resp()["next_filters"]) == 0);
    CHECK(captured.url == base + "gps-track/received/count-grouped?api_key=a%26b&from_ts=1&group_period=6h&trim_ts=2");
    filters = Json::Value(Json::objectValue);
    filters["distinct"] = "false";
    filters["group_field"] = "";
    CHECK(sdk.get_oa_depot_detection_statistics(0, 4, filters) == 0);
    CHECK(captured.url == base + "depot/detected/count-grouped?api_key=a%26b&distinct=false&from_ts=0&group_field=&trim_ts=4");
    filters = Json::Value(Json::objectValue);
    filters["algorithm_type"] = "enabled";
    CHECK(sdk.get_oa_route_creation_statistics(1, 2, filters) == 0 && captured.url.find("algorithm_type=enabled") != std::string::npos);
    const auto before = transfers;
    CHECK(sdk.get_oa_stop_detection_statistics(1, 2, filters) == CRoute4Me::ERR_PARAM);
    filters["algorithm_type"] = false;
    CHECK(sdk.get_oa_route_creation_statistics(1, 2, filters) == CRoute4Me::ERR_PARAM_TP && transfers == before);
    response = R"({"data":{}})";
    CHECK(sdk.get_oa_analysis_session_statistics(1, 2) == CRoute4Me::ERR_JSON);
    status = 403;
    CHECK(sdk.get_oa_gps_track_statistics(1, 2) == CRoute4Me::ERR_HTTP && detached());
    status = 200;
    response = R"({"data":[]})";
    return sdk.get_oa_telematics_connection_statistics(1, 2) == 0 && detached();
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("a&b");
        passed = check(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
