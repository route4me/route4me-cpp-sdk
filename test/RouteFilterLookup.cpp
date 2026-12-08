#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    if (argc != 3 || (action != "filter" && action != "lookup")) {
        std::cout << "Usage: RouteFilterLookup filter BODY.json | lookup BODY.json\n"
                  << "Set ROUTE4ME_API_KEY. lookup returns candidates without inserting a destination.\n";
        return argc == 1 ? 0 : 2;
    }
    std::ifstream input(argv[2]);
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value body;
    std::string errors;
    if (!input || !Json::parseFromStream(reader, input, &body, &errors) || !body.isObject()) {
        std::cerr << "Supply one route query JSON object\n";
        return 2;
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
        result = action == "filter" ? sdk.get_routes_by_filter_v51(body) : sdk.lookup_routes_for_new_destination_v5(body);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Route query failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
