#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 4) {
        std::cout << "Usage: DepotSimulation DEPOTS.csv LOCATIONS.csv FIELDS.json\n";
        return argc == 1 ? 0 : 2;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY for the depot simulation.\n";
        return 2;
    }
    if (!std::ifstream(argv[1], std::ios::binary) || !std::ifstream(argv[2], std::ios::binary)) {
        std::cerr << "Supply readable depots and locations CSV files.\n";
        return 2;
    }
    std::ifstream input(argv[3]);
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value fields;
    std::string errors;
    if (!input || !Json::parseFromStream(reader, input, &fields, &errors) || !fields.isObject()) {
        std::cerr << "Supply a JSON object of simulation fields.\n";
        return 2;
    }
    for (const auto& value : fields) {
        if (!value.isString()) {
            std::cerr << "Supply simulation field values as strings.\n";
            return 2;
        }
    }

    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        result = sdk.create_depot_simulation(argv[1], argv[2], fields);
    }
    CRoute4Me::cleanup();
    if (result) std::cerr << "Depot simulation failed with SDK error " << result << '\n';
    else std::cout << "Depot simulation submitted. The job identifier is in result.job.\n";
    return result ? 1 : 0;
}
