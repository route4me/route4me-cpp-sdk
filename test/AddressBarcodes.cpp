#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    if (argc != 3 || (action != "get" && action != "save")) {
        std::cout << "Usage: AddressBarcodes get FILTERS.json | save BARCODES.json\n"
                  << "Set ROUTE4ME_API_KEY. The save action stores barcode scans.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value data;
    Json::CharReaderBuilder reader;
    reader["failIfExtra"] = true;
    std::string errors;
    std::ifstream input(argv[2]);
    if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
        std::cerr << "Supply one JSON object in the input file.\n";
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
        result = action == "get" ? sdk.get_address_barcodes(data) : sdk.save_address_barcodes(data);
        if (result == 0)
            std::cout << Json::StyledWriter().write(sdk.get_json_resp());
        else
            std::cerr << "Address barcode request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
