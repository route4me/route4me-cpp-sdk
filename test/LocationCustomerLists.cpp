#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    if (argc != 3 || (action != "locations" && action != "customers")) {
        std::cout << "Usage: LocationCustomerLists locations|customers REQUEST.json\nSet ROUTE4ME_API_KEY.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value options;
    std::string errors;
    std::ifstream input(argv[2]);
    if (!input || !Json::parseFromStream(reader, input, &options, &errors) || !options.isObject()) {
        std::cerr << "Supply one JSON object.\n";
        return 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to run this example.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        result = action == "locations" ? sdk.get_locations_list_v5(options) : sdk.get_customers_list_v5(options);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "List request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
