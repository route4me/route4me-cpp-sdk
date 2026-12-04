#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    if (argc != 3 || (action != "planned" && action != "actual" && action != "combined")) {
        std::cout << "Usage: OARouteData planned ROUTE_ID | actual ANALYZED_ROUTE_ID | combined ANALYZED_ROUTE_ID\n"
                  << "Set ROUTE4ME_API_KEY for these OA query-key reads.\n";
        return argc == 1 ? 0 : 2;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!*argv[2] || !key || !*key) {
        std::cerr << "Supply a nonempty identifier and set ROUTE4ME_API_KEY\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        result = action == "planned" ? sdk.get_oa_route_data(argv[2]) : action == "actual" ?
            sdk.get_oa_actual_route_data(argv[2]) : sdk.get_oa_combined_route_data(argv[2]);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "OA route-data request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
