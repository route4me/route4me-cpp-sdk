#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool exportFile = action == "export" && argc == 4 && *argv[2] && *argv[3];
    const bool findAsset = action == "find-asset" && argc == 4 && *argv[2] && *argv[3];
    const bool routeUsers = action == "route-users" && argc == 3 && *argv[2];
    if (!(exportFile || findAsset || routeUsers || (action == "users" && argc == 2) ||
          ((action == "history" || action == "raw" || action == "search-users") && argc == 3 && *argv[2]))) {
        std::cout << "Usage: GPSTracking history FILTERS.json | raw FILTERS.json | users | search-users QUERY\n"
                  << "       GPSTracking route-users ROUTE_ID\n"
                  << "       GPSTracking export FILTERS.json OUTPUT_FILE\n"
                  << "       GPSTracking find-asset QUERY OUTPUT_FILE\n"
                  << "Set ROUTE4ME_API_KEY. File output overwrites OUTPUT_FILE on HTTP success.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value filters(Json::objectValue);
    if (action == "history" || action == "raw" || exportFile) {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        std::ifstream input(argv[2]);
        if (!input || !Json::parseFromStream(reader, input, &filters, &errors) || !filters.isObject()) {
            std::cerr << "Supply one JSON history filter object.\n";
            return 1;
        }
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to run this example.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        Json::Value matches;
        if (exportFile)
            result = sdk.export_tracking_history_v5(filters);
        else if (findAsset)
            result = sdk.find_asset_route_raw(argv[2]);
        else if (action == "history")
            result = sdk.get_device_location_history(filters);
        else if (action == "raw")
            result = sdk.get_device_location_history_raw(filters);
        else if (action == "users")
            result = sdk.get_user_locations();
        else if (routeUsers)
            result = sdk.get_user_locations_for_route(argv[2], matches);
        else
            result = sdk.search_user_locations(argv[2]);
        if (result == 0) {
            if (exportFile || findAsset) {
                const auto bytes = sdk.get_raw_resp();
                std::ofstream output(argv[3], std::ios::binary);
                output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
                output.close();
                if (!output) {
                    std::cerr << "Could not write the output file.\n";
                    result = 1;
                }
            } else if (action == "raw") {
                const auto& raw = sdk.get_raw_resp();
                std::cout.write(raw.data(), static_cast<std::streamsize>(raw.size()));
            } else
                std::cout << Json::StyledWriter().write(routeUsers ? matches : sdk.get_json_resp());
        } else
            std::cerr << "Location request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
