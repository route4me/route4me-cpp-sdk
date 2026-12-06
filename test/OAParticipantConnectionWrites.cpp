#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool create = action == "create" && argc == 4;
    const bool rename = action == "rename" && argc == 5;
    const bool remove = action == "delete" && argc == 4;
    if ((!create && !rename && !remove) || !*argv[2] || ((rename || remove) && !*argv[3])) {
        std::cout << "Usage: OAParticipantConnectionWrites create PARTICIPANT_ID FIELDS.json | "
                     "rename PARTICIPANT_ID CONNECTION_ID NAME | "
                     "delete PARTICIPANT_ID CONNECTION_ID\n"
                  << "Set ROUTE4ME_API_KEY. Select one explicit create, rename or delete request.\n";
        return argc == 1 ? 0 : 1;
    }

    Json::Value fields;
    if (create) {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        std::ifstream input(argv[3]);
        if (!input || !Json::parseFromStream(reader, input, &fields, &errors) || !fields.isObject()) {
            std::cerr << "Supply one JSON fields object.\n";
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
        if (create)
            result = sdk.create_oa_participant_telematics_connection(argv[2], fields);
        else if (rename)
            result = sdk.rename_oa_participant_telematics_connection(argv[2], argv[3], argv[4]);
        else
            result = sdk.delete_oa_participant_telematics_connection(argv[2], argv[3]);
    }
    CRoute4Me::cleanup();
    if (result == 0)
        std::cout << "OA participant connection request completed.\n";
    else
        std::cerr << "OA participant connection request failed with SDK error " << result << '\n';
    return result == 0 ? 0 : 1;
}
