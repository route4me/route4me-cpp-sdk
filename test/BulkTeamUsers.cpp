#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    if ((argc != 3 && argc != 4) || std::string_view(argv[1]) != "insert") {
        std::cout << "Usage: BulkTeamUsers insert USERS.json [fail|overwrite|skip]\n"
                  << "Set ROUTE4ME_API_KEY. This action inserts the selected team users once.\n";
        return argc == 1 ? 0 : 2;
    }
    const char* conflicts = argc == 4 ? argv[3] : nullptr;
    if (conflicts && std::string_view(conflicts) != "fail" && std::string_view(conflicts) != "overwrite" &&
        std::string_view(conflicts) != "skip") {
        std::cerr << "Choose fail, overwrite or skip\n";
        return 2;
    }
    Json::Value users;
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    std::ifstream input(argv[2]);
    if (!input || !Json::parseFromStream(reader, input, &users, &errors) || !users.isArray() || users.empty()) {
        std::cerr << "Supply one nonempty JSON array of user objects\n";
        return 2;
    }
    for (const auto& user : users) {
        if (!user.isObject()) {
            std::cerr << "Every user must be a JSON object\n";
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
        result = sdk.bulk_create_team_users(users, conflicts);
        if (result == 0) std::cout << "Bulk team user request succeeded\n";
        else std::cerr << "Bulk team user request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
