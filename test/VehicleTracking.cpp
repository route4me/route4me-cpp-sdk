#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool track = action == "track" && (argc == 3 || argc == 4) && *argv[2];
    const bool search = action == "search" && argc == 3;
    const bool locations = action == "locations";
    if (!track && !search && !locations) {
        std::cout << "Usage: VehicleTracking track VEHICLE_ID [OPTIONS.json]\n"
                     "       VehicleTracking search DATA.json\n"
                     "       VehicleTracking locations [VEHICLE_ID ...]\n"
                     "Set ROUTE4ME_API_KEY to run an action.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value data(Json::objectValue);
    if (search || (track && argc == 4)) {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        std::ifstream input(argv[search ? 2 : 3]);
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "Supply one JSON object.\n";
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
        if (locations)
            result = sdk.get_latest_vehicle_locations_v5(std::vector<std::string>(argv + 2, argv + argc));
        else if (track)
            result = sdk.get_vehicle_track_v5(argv[2], data);
        else
            result = sdk.search_vehicles_v5(data);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Vehicle operation failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
