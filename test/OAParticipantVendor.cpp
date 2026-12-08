#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string role = argc > 1 ? argv[1] : "";
    const std::string action = argc > 2 ? argv[2] : "";
    const bool participant_or_vendor = role == "participant" || role == "vendor";
    const bool can_create = participant_or_vendor || role == "admin";
    const bool create = action == "create" && argc == 4 && can_create;
    const bool update = action == "update" && argc == 5 && (can_create || role == "affiliate");
    if ((!create && !update) || (update && !*argv[3])) {
        std::cout << "Usage: OAParticipantVendor {participant|vendor|admin} create FIELDS.json | "
                     "{participant|vendor|admin|affiliate} update USER_ID FIELDS.json\n"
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
        else if (role == "vendor")
            result = create ? sdk.create_oa_user_vendor(fields) :
                              sdk.update_oa_user_vendor(argv[3], fields);
        else if (role == "admin")
            result = create ? sdk.create_oa_user_admin(fields) :
                              sdk.update_oa_user_admin(argv[3], fields);
        else
            result = sdk.update_oa_user_affiliate(argv[3], fields);
    }
    CRoute4Me::cleanup();
    const char* subject = participant_or_vendor ? "OA participant/vendor" : "OA account";
    if (result == 0)
        std::cout << subject << " request completed.\n";
    else
        std::cerr << subject << " request failed with SDK error " << result << '\n';
    return result == 0 ? 0 : 1;
}
