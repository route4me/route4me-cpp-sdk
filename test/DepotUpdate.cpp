#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view resource = argc > 1 ? argv[1] : "";
    if (argc != 4 || (resource != "depot" && resource != "job")) {
        std::cout << "Usage: DepotUpdate depot|job ID FIELDS.json\n";
        return argc == 1 ? 0 : 2;
    }
    std::ifstream input(argv[3]);
    Json::Value fields;
    Json::CharReaderBuilder reader;
    reader["failIfExtra"] = true;
    std::string errors;
    if (!input || !Json::parseFromStream(reader, input, &fields, &errors) || !fields.isObject()) {
        std::cerr << "Supply a JSON object of form fields.\n";
        return 2;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY for the depot update.\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        result = resource == "depot" ? sdk.update_simulation_depot(argv[2], fields) :
                                       sdk.update_depot_simulation_job(argv[2], fields);
    }
    CRoute4Me::cleanup();
    if (result) std::cerr << "Depot update failed with SDK error " << result << '\n';
    else std::cout << "Depot update request completed.\n";
    return result ? 1 : 0;
}
