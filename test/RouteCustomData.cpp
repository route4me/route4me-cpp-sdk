#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool get = action == "get" && argc == 3;
    const bool replace = action == "replace" && argc == 4;
    const bool bulk = action == "bulk" && argc == 3;
    const bool keys = action == "keys" && argc == 2;
    if (!get && !replace && !bulk && !keys) {
        std::cout << "Usage: RouteCustomData get ROUTE_ID | replace ROUTE_ID DATA.json | bulk IDS.json | keys\n"
                  << "Replace sends the complete dictionary and removes omitted keys.\n";
        return argc == 1 ? 0 : 2;
    }
    Json::Value data;
    if (replace || bulk) {
        std::ifstream input(argv[replace ? 3 : 2]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) ||
            (replace ? !data.isObject() : !data.isArray())) {
            std::cerr << "Supply a dictionary for replace, or a route ID array for bulk\n";
            return 2;
        }
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        result = get ? sdk.get_route_custom_data_v5(argv[2]) : replace ? sdk.update_route_custom_data_v5(argv[2], data) :
            bulk ? sdk.get_bulk_route_custom_data_v5(data) : sdk.get_route_custom_data_keys_v5();
        if (result != 0) std::cerr << "Route custom-data request failed: " << result << '\n';
        else if (replace) std::cout << "Route custom data replaced\n";
        else std::cout << sdk.get_json_resp().toStyledString();
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
