#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    if (argc != 3 || (action != "combined" && action != "clusters" && action != "heatmap" &&
                      action != "territories" && action != "export-columns" && action != "start-export")) {
        std::cout << "Usage: LocationReads combined|clusters|heatmap|territories|export-columns REQUEST.json\n"
                     "       LocationReads start-export REQUEST.json\n"
                     "Set ROUTE4ME_API_KEY. The start-export action submits a new export job.\n";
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
        if (action == "combined") result = sdk.get_locations_combined_v5(options);
        else if (action == "clusters") result = sdk.get_locations_clustering_v5(options);
        else if (action == "heatmap") result = sdk.get_locations_heatmap_v5(options);
        else if (action == "territories") result = sdk.get_locations_territories_v5(options);
        else if (action == "start-export") result = sdk.export_locations_v5(options);
        else result = sdk.get_locations_export_columns_v5(options);
        if (result != 0) std::cerr << "Location request failed with SDK error " << result << '\n';
        else if (action == "start-export")
            std::cout << "Export submission returned HTTP " << sdk.get_json_resp()["status"].asInt() << '\n';
        else std::cout << sdk.get_json_resp().toStyledString();
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
