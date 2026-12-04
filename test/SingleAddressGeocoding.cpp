#include <cstdlib>
#include <iostream>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 2 || !*argv[1]) {
        std::cout << "Usage: SingleAddressGeocoding ADDRESS\nSet ROUTE4ME_API_KEY.\n";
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
        result = sdk.geocode_address(argv[1]);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Geocoding request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
