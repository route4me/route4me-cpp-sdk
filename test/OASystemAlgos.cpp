#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 2 || std::string_view(argv[1]) != "list") {
        std::cout << "Usage: OASystemAlgos list\nSet ROUTE4ME_API_KEY for this OA query-key request.\n";
        return argc == 1 ? 0 : 2;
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
        result = sdk.get_oa_system_algos();
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "System algorithms request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
