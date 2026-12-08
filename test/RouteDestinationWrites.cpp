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
    const bool move = action == "move" && argc == 4;
    if (!update && !remove && !move) {
        std::cout << "Usage: RouteDestinationWrites update BODY.json | delete DESTINATION_ID | move TARGET_ROUTE_ID BODY.json\n"
                  << "These actions change route destinations. Set ROUTE4ME_API_KEY.\n";
        return argc == 1 ? 0 : 2;
    }
    Json::Value data;
    if (update || move) {
        std::ifstream input(argv[move ? 3 : 2]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "Supply a JSON object in the body file\n";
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
        if (move) result = sdk.move_addresses_from_route(argv[2], data);
        else if (update) result = sdk.update_route_destination_v5(data);
        else result = sdk.delete_route_destination_v5(argv[2]);
        if (result == 0) std::cout << "Destination request completed\n";
        else std::cerr << "Destination request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
