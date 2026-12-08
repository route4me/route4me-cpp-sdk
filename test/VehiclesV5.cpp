#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool page = action == "page" || action == "legacy-page";
    if (!((action == "create" && argc == 3) || (action == "update" && argc == 4 && *argv[2]) ||
          ((action == "get" || action == "delete" || action == "license") && argc == 3 && *argv[2]) ||
          (page && (argc == 2 || argc == 3)))) {
        std::cout << "Usage: VehiclesV5 create DATA.json | get ID | update ID DATA.json | delete ID | "
                     "page [OPTIONS.json] | legacy-page [OPTIONS.json] | license PLATE\nSet ROUTE4ME_API_KEY. Create, update and delete modify vehicle records.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value data(Json::objectValue);
    const char* file = action == "update" ? argv[3] :
        ((action == "create" || (page && argc == 3)) ? argv[2] : nullptr);
    if (file) {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        std::ifstream input(file);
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
        if (action == "create") result = sdk.create_vehicle_v5(data);
        else if (action == "get") result = sdk.get_vehicle_v5(argv[2]);
        else if (action == "update") result = sdk.update_vehicle_v5(argv[2], data);
        else if (action == "delete") result = sdk.delete_vehicle_v5(argv[2]);
        else if (action == "license") result = sdk.get_vehicle_profile_by_license_plate(argv[2]);
        else if (action == "legacy-page") result = sdk.get_vehicles_paginated_legacy(data);
        else result = sdk.get_vehicles_paginated_v5(data);
        if (result == 0)
            std::cout << Json::StyledWriter().write(sdk.get_json_resp());
        else
            std::cerr << "Vehicle request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
