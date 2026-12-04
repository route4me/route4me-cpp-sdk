#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool list = action == "list" && (argc == 3 || argc == 4);
    const bool single = action == "get" && argc == 3;
    if (!list && !single) {
        std::cout << "Usage: OADepots list MEMBER_ID [ALGO_ID] | get DEPOT_ID\n"
                  << "Set ROUTE4ME_API_KEY for these OA query-key reads.\n";
        return argc == 1 ? 0 : 2;
    }
    if (!*argv[2]) {
        std::cerr << "Supply a nonempty member or depot ID\n";
        return 2;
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
        result = list ? sdk.get_oa_depots(argv[2], argc == 4 ? argv[3] : "") : sdk.get_oa_depot(argv[2]);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "OA depot request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
