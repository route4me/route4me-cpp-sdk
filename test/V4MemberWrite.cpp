#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    if (argc != 3 || !*argv[2] || (action != "create" && action != "update" && action != "delete")) {
        std::cout << "Usage: V4MemberWrite create BODY.json | update BODY.json | delete MEMBER_ID\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value member;
    if (action != "delete") {
        std::ifstream input(argv[2]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &member, &errors) || !member.isObject()) {
            std::cerr << "Supply a JSON object containing the member fields.\n";
            return 1;
        }
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to change a member.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (action == "create") result = sdk.create_user_v4(member);
        else if (action == "update") result = sdk.update_user_v4(member);
        else result = sdk.delete_user_v4(argv[2]);
    }
    CRoute4Me::cleanup();
    if (result != 0) std::cerr << "Member request failed with SDK error " << result << '\n';
    else std::cout << "Member request succeeded\n";
    return result == 0 ? 0 : 1;
}
