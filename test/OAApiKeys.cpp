#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool list = action == "list" && argc == 2;
    const bool create = action == "create" && argc == 3 && *argv[2];
    if (!list && !create) {
        std::cout << "Usage: OAApiKeys list | create USER_ID\n";
        return argc == 1 ? 0 : 1;
    }
    const char* token = std::getenv("ROUTE4ME_OA_AUTH_TOKEN");
    if (!token || !*token) {
        std::cerr << "Set ROUTE4ME_OA_AUTH_TOKEN to an authorized OA session token.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk("");
        result = list ? sdk.get_oa_api_keys(token) : sdk.create_oa_api_key(token, argv[2]);
        if (result != 0) std::cerr << "OA key request failed with SDK error " << result << '\n';
        else if (list) std::cout << "Returned records: " << sdk.get_json_resp()["data"].size() << '\n';
        else std::cout << "OA key record created\n";
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
