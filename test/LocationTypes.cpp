#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool list = action == "list" && argc == 2;
    const bool read = action == "get" && argc == 3 && *argv[2];
    const bool remove = action == "delete" && argc == 3 && *argv[2];
    const bool create = action == "create" && argc == 3;
    const bool update = action == "update" && argc == 4 && *argv[2];
    if (!list && !read && !remove && !create && !update) {
        std::cout << "Usage: LocationTypes list\n"
                     "       LocationTypes get|delete LOCATION_TYPE_ID\n"
                     "       LocationTypes create DATA.json\n"
                     "       LocationTypes update LOCATION_TYPE_ID DATA.json\n"
                     "Set ROUTE4ME_API_KEY. Create, update and delete change records.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value data;
    if (create || update) {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        std::ifstream input(argv[create ? 2 : 3]);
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
        if (list) result = sdk.get_location_types_v5();
        else if (read) result = sdk.get_location_type_v5(argv[2]);
        else if (remove) result = sdk.delete_location_type_v5(argv[2]);
        else if (create) result = sdk.create_location_type_v5(data);
        else result = sdk.update_location_type_v5(argv[2], data);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Location type operation failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
