#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool ids = action == "ids" && argc == 4;
    const bool territories = action == "territories" && argc == 4;
    const bool areas = action == "areas" && argc == 3;
    if (!(ids || territories || areas)) {
        std::cout << "Usage: AddressBookExports ids IDS.json FILENAME | territories IDS.json FILENAME | areas FILTER.json\n"
                  << "Set ROUTE4ME_API_KEY. Submits one export and prints its job envelope without polling or downloading.\n";
        return argc == 1 ? 0 : 2;
    }
    Json::Value input;
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    std::ifstream file(argv[2]);
    if (!file || !Json::parseFromStream(reader, file, &input, &errors) ||
        (areas ? !input.isObject() : !input.isArray())) {
        std::cerr << "Supply one unambiguous JSON ID array or area filter object\n";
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
        result = ids ? sdk.export_address_book_contacts_by_ids_v5(input, argv[3]) :
                 territories ? sdk.export_address_book_contacts_by_area_ids_v5(input, argv[3]) :
                               sdk.export_address_book_contacts_by_areas_v5(input);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Export submission failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
