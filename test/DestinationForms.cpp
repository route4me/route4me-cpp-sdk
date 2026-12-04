#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool move = action == "move" && (argc == 4 || argc == 5);
    const bool remove = action == "delete" && argc == 3;
    if (!(move || remove)) {
        std::cout << "Usage: DestinationForms move TO_ROUTE_ID DESTINATION_ID [AFTER_DESTINATION_ID] | delete IDS.json\n"
                  << "Set ROUTE4ME_API_KEY. Both actions change route destinations.\n";
        return argc == 1 ? 0 : 2;
    }
    if (move && (!*argv[2] || !*argv[3] || (argc == 5 && !*argv[4]))) {
        std::cerr << "Supply nonempty route and destination IDs\n";
        return 2;
    }
    Json::Value ids;
    if (remove) {
        std::ifstream input(argv[2]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &ids, &errors) || !ids.isArray() || ids.empty()) {
            std::cerr << "Supply a nonempty JSON array of positive destination IDs\n";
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
        result = move ? sdk.move_route_destination(argv[2], argv[3], argc == 5 ? argv[4] : nullptr)
                      : sdk.delete_route_destinations(ids);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Destination request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
