#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool update = action == "update" && argc == 3;
    const bool remove = action == "delete" && argc == 3;
    if (!update && !remove) {
        std::cout << "Usage: RouteDestinationWrites update BODY.json | delete DESTINATION_ID\n"
                  << "Both actions change a route destination. Set ROUTE4ME_API_KEY.\n";
        return argc == 1 ? 0 : 2;
    }
    Json::Value data;
    if (update) {
        std::ifstream input(argv[2]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "Supply a destination JSON object\n";
            return 2;
        }
    } else if (!*argv[2]) {
        std::cerr << "Supply a destination ID\n";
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
        result = update ? sdk.update_route_destination_v5(data) : sdk.delete_route_destination_v5(argv[2]);
        if (result == 0) std::cout << "Destination request completed\n";
        else std::cerr << "Destination request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
