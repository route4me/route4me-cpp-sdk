#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const bool autocomplete = argc == 5 && std::string_view(argv[1]) == "autocomplete" && *argv[2];
    const bool distance = argc == 4 && std::string_view(argv[1]) == "distance" && *argv[2] && *argv[3];
    auto booleanFlag = [](std::string_view value) { return value == "true" || value == "false"; };
    if (!((argc == 2 && *argv[1]) || distance || (autocomplete && booleanFlag(argv[3]) && booleanFlag(argv[4])))) {
        std::cout << "Usage: SingleAddressGeocoding ADDRESS\n"
                  << "       SingleAddressGeocoding distance START_ADDRESS END_ADDRESS\n"
                  << "       SingleAddressGeocoding autocomplete ADDRESS INCLUDE_ADDRESS_BOOK INCLUDE_ORDERS\n"
                  << "Use true or false for both flags and set ROUTE4ME_API_KEY.\n";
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
        if (distance)
            result = sdk.calculate_distance(argv[2], argv[3]);
        else if (autocomplete)
            result = sdk.autocomplete_address(argv[2], std::string_view(argv[3]) == "true", std::string_view(argv[4]) == "true");
        else
            result = sdk.geocode_address(argv[1]);
        if (result != 0)
            std::cerr << "Address request failed with SDK error " << result << '\n';
        else if (distance)
            std::cout << sdk.get_raw_resp() << '\n';
        else
            std::cout << sdk.get_json_resp().toStyledString();
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
