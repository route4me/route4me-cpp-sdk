#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool list = action == "list" && (argc == 2 || argc == 3);
    const bool create = action == "create" && argc == 3;
    const bool update = action == "update" && argc == 4;
    const bool byId = (action == "get" || action == "delete") && argc == 3;
    if (!(list || create || update || byId)) {
        std::cout << "Usage: VehicleCapacityProfiles list [OPTIONS.json] | create BODY.json | get ID | update ID BODY.json | delete ID\n"
                  << "Set ROUTE4ME_API_KEY. Create, update and delete change capacity profiles.\n";
        return argc == 1 ? 0 : 2;
    }
    if ((update || byId) && !*argv[2]) {
        std::cerr << "Supply a nonempty capacity profile ID\n";
        return 2;
    }
    Json::Value data(Json::objectValue);
    if (create || update || (list && argc == 3)) {
        std::ifstream input(argv[update ? 3 : 2]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "Supply one unambiguous JSON object\n";
            return 2;
        }
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "ROUTE4ME_API_KEY is required\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (list) result = sdk.get_vehicle_capacity_profiles(data);
        else if (create) result = sdk.create_vehicle_capacity_profile(data);
        else if (update) result = sdk.update_vehicle_capacity_profile(argv[2], data);
        else if (action == "get") result = sdk.get_vehicle_capacity_profile(argv[2]);
        else result = sdk.delete_vehicle_capacity_profile(argv[2]);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Capacity profile request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
