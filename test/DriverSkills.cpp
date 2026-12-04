#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 4 || std::string_view(argv[1]) != "set") {
        std::cout << "Usage: DriverSkills set USER_ID SKILLS.json\n"
                  << "Set ROUTE4ME_API_KEY. Sends the supplied skills as one comma-joined field;\n"
                  << "does not read or append existing skills. SKILLS.json is a nonempty string array.\n";
        return argc == 1 ? 0 : 2;
    }
    if (!*argv[2]) {
        std::cerr << "Supply a nonempty team user ID\n";
        return 2;
    }
    Json::Value skills;
    std::ifstream input(argv[3]);
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    if (!input || !Json::parseFromStream(reader, input, &skills, &errors) || !skills.isArray() || skills.empty()) {
        std::cerr << "Supply a nonempty JSON string array\n";
        return 2;
    }
    for (const auto& skill : skills) {
        if (!skill.isString()) {
            std::cerr << "Each driver skill must be a string\n";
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
        result = sdk.add_driver_skills(argv[2], skills);
        if (result == 0) std::cout << "Driver skills request succeeded\n";
        else std::cerr << "Driver skills request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
