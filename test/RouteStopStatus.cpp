#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 4 || std::string_view(argv[1]) != "set") {
        std::cout << "Usage: RouteStopStatus set STATUS DESTINATION_IDS.json\n"
                  << "STATUS: Skipped, Completed, Failed or Empty. This changes the selected stops.\n"
                  << "Set ROUTE4ME_API_KEY; the file must contain a nonempty array of integer IDs.\n";
        return argc == 1 ? 0 : 2;
    }
    const std::string_view status = argv[2];
    if (status != "Skipped" && status != "Completed" && status != "Failed" && status != "Empty") {
        std::cerr << "Supply one of the documented status values with matching case\n";
        return 2;
    }
    std::ifstream input(argv[3]);
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value ids;
    std::string errors;
    if (!input || !Json::parseFromStream(reader, input, &ids, &errors) || !ids.isArray() || ids.empty()) {
        std::cerr << "Supply one nonempty JSON array of destination IDs\n";
        return 2;
    }
    for (const auto& id : ids) {
        if (id.type() != Json::intValue && id.type() != Json::uintValue) {
            std::cerr << "Destination IDs must be JSON integers\n";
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
        result = sdk.update_route_stop_status(ids, argv[2]);
        if (result == 0) std::cout << "Stop status update succeeded\n";
        else std::cerr << "Stop status update failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
