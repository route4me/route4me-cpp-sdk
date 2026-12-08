#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool login = action == "login" && argc == 2;
    const bool logout = action == "logout" && argc == 2;
    const bool registration = action == "register-participant" && argc == 3;
    if (!login && !logout && !registration) {
        std::cout << "Usage: OALoginRegistration login | logout | register-participant FIELDS.json\n";
        return argc == 1 ? 0 : 2;
    }

    const char* key = "";
    const char* email = nullptr;
    const char* password = nullptr;
    Json::Value fields;
    if (login) {
        email = std::getenv("ROUTE4ME_OA_EMAIL");
        password = std::getenv("ROUTE4ME_OA_PASSWORD");
        if (!email || !*email || !password || !*password) {
            std::cerr << "Set ROUTE4ME_OA_EMAIL and ROUTE4ME_OA_PASSWORD for login.\n";
            return 2;
        }
    } else if (registration) {
        key = std::getenv("ROUTE4ME_API_KEY");
        if (!key || !*key) {
            std::cerr << "Set ROUTE4ME_API_KEY for registration.\n";
            return 2;
        }
        std::ifstream input(argv[2]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &fields, &errors) || !fields.isObject()) {
            std::cerr << "Supply one registration fields object in the JSON file.\n";
            return 2;
        }
    }

    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (logout) {
            const char* cookie = std::getenv("ROUTE4ME_OA_SESSION_COOKIE");
            result = sdk.logout_oa_user(cookie ? cookie : "");
        } else {
            result = login ? sdk.login_oa_user(email, password) : sdk.register_oa_participant(fields);
        }
    }
    CRoute4Me::cleanup();
    if (result == 0)
        std::cout << "OA request completed.\n";
    else
        std::cerr << "OA request failed with SDK error " << result << '\n';
    return result == 0 ? 0 : 1;
}
