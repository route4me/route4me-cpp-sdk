#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 3 || std::string_view(argv[1]) != "save" || !*argv[2]) {
        std::cout << "Usage: SaveGeocodedAddresses save TEMPORARY_OPTIMIZATION_ID\n"
                  << "Set ROUTE4ME_API_KEY. This saves previously geocoded temporary addresses to the address book.\n";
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
        result = sdk.save_geocoded_addresses(argv[2]);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Saving geocoded addresses failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
