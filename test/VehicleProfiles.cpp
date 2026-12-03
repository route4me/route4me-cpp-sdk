#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

static void usage()
{
    std::cout << "Usage: VehicleProfiles list [FILTERS_JSON_FILE]\n"
              << "       VehicleProfiles create PROFILE_JSON_FILE\n"
              << "       VehicleProfiles get PROFILE_ID\n"
              << "       VehicleProfiles update PROFILE_ID CHANGES_JSON_FILE\n"
              << "       VehicleProfiles delete PROFILE_ID\n"
              << "Set ROUTE4ME_API_KEY before running. Create, update and delete change account data.\n";
}

int main(int argc, char** argv)
{
    const std::string operation = argc > 1 ? argv[1] : "";
    if (!((operation == "list" && (argc == 2 || argc == 3)) ||
          ((operation == "create" || operation == "get" || operation == "delete") && argc == 3) ||
          (operation == "update" && argc == 4))) {
        usage();
        return argc == 1 ? 0 : 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to run this example.\n";
        return 1;
    }

    Json::Value data(Json::objectValue);
    const bool hasInput = operation == "create" || operation == "update" || (operation == "list" && argc == 3);
    if (hasInput) {
        std::ifstream input(argv[operation == "update" ? 3 : 2]);
        Json::CharReaderBuilder reader;
        reader["failIfExtra"] = true;
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "The input file must contain one JSON object.\n";
            return 1;
        }
    }

    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (operation == "list")
            result = hasInput ? sdk.get_vehicle_profiles(data) : sdk.get_vehicle_profiles();
        else if (operation == "create")
            result = sdk.create_vehicle_profile(data);
        else if (operation == "get")
            result = sdk.get_vehicle_profile(argv[2]);
        else if (operation == "delete")
            result = sdk.delete_vehicle_profile(argv[2]);
        else
            result = sdk.update_vehicle_profile(argv[2], data);

        if (result == 0)
            std::cout << sdk.get_json_resp().toStyledString();
        else
            std::cerr << "Vehicle profile request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
