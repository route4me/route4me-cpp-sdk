#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string role = argc > 1 ? argv[1] : "";
    const std::string action = argc > 2 ? argv[2] : "";
    const bool known_role = role == "participant" || role == "vendor";
    const bool create = action == "create" && argc == 4;
    const bool update = action == "update" && argc == 5;
    if (!known_role || (!create && !update) || (update && !*argv[3])) {
        std::cout << "Usage: OAParticipantVendor {participant|vendor} create FIELDS.json | "
                     "{participant|vendor} update USER_ID FIELDS.json\n"
                  << "Set ROUTE4ME_API_KEY. Select one explicit create or update request.\n";
        return argc == 1 ? 0 : 1;
    }

    Json::Value fields;
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    std::ifstream input(argv[create ? 3 : 4]);
    if (!input || !Json::parseFromStream(reader, input, &fields, &errors) || !fields.isObject()) {
        std::cerr << "Supply one JSON fields object.\n";
        return 1;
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
        if (role == "participant")
            result = create ? sdk.create_oa_participant(fields) :
                              sdk.update_oa_participant(argv[3], fields);
        else
            result = create ? sdk.create_oa_user_vendor(fields) :
                              sdk.update_oa_user_vendor(argv[3], fields);
    }
    CRoute4Me::cleanup();
    if (result == 0)
        std::cout << "OA participant/vendor request completed.\n";
    else
        std::cerr << "OA participant/vendor request failed with SDK error " << result << '\n';
    return result == 0 ? 0 : 1;
}
