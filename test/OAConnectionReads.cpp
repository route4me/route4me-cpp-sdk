#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool list = action == "list" && (argc == 2 || argc == 3);
    const bool single = action == "get" && argc == 4 && *argv[2] && *argv[3];
    if (!list && !single) {
        std::cout << "Usage: OAConnectionReads list [PAGINATION.json] | get PARTICIPANT_ID CONNECTION_ID\n"
                  << "Set ROUTE4ME_API_KEY for one OA read. Output contains only a count or completion message.\n";
        return argc == 1 ? 0 : 1;
    }

    Json::Value pagination(Json::objectValue);
    if (list && argc == 3) {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        std::ifstream input(argv[2]);
        if (!input || !Json::parseFromStream(reader, input, &pagination, &errors) ||
            !pagination.isObject()) {
            std::cerr << "Supply one JSON pagination object.\n";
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
        result = list ? sdk.get_oa_telematics_connections(pagination) :
                        sdk.get_oa_participant_telematics_connection(argv[2], argv[3]);
        if (result != 0)
            std::cerr << "OA connection request failed with SDK error " << result << '\n';
        else if (list)
            std::cout << "Connections returned: " << sdk.get_json_resp()["data"].size() << '\n';
        else
            std::cout << "Participant connection read completed.\n";
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
