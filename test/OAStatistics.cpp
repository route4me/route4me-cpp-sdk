#include <charconv>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

namespace {
using Read = int (CRoute4Me::*)(Json::Int64, Json::Int64, const Json::Value&);
struct Resource { std::string_view name; Read read; };
constexpr Resource resources[] = {
    {"gps-track", &CRoute4Me::get_oa_gps_track_statistics},
    {"analysis-session", &CRoute4Me::get_oa_analysis_session_statistics},
    {"depot-detection", &CRoute4Me::get_oa_depot_detection_statistics},
    {"route-creation", &CRoute4Me::get_oa_route_creation_statistics},
    {"route-destination", &CRoute4Me::get_oa_route_destination_statistics},
    {"stop-detection", &CRoute4Me::get_oa_stop_detection_statistics},
    {"telematics-connection", &CRoute4Me::get_oa_telematics_connection_statistics},
};

bool integer(std::string_view input, Json::Int64& value)
{
    const char* end = input.data() + input.size();
    const auto result = std::from_chars(input.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end;
}
}

int main(int argc, char** argv)
{
    if (argc != 4) {
        std::cout << "Usage: OAStatistics RESOURCE FROM_TS TRIM_TS\nResources:";
        for (const auto& resource : resources) std::cout << ' ' << resource.name;
        std::cout << '\n';
        return argc == 1 ? 0 : 2;
    }
    Read read = nullptr;
    for (const auto& resource : resources)
        if (resource.name == argv[1]) read = resource.read;
    Json::Int64 from, until;
    if (!read || !integer(argv[2], from) || !integer(argv[3], until)) {
        std::cerr << "Supply a listed resource and integer timestamps.\n";
        return 2;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to read grouped statistics.\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        result = (sdk.*read)(from, until, Json::Value(Json::objectValue));
        if (!result) std::cout << sdk.get_json_resp()["data"].size() << " groups\n";
        else std::cerr << "Statistics failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result ? 1 : 0;
}
