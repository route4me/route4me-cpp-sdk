#include <cstdlib>
#include <fstream>
#include <iostream>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::cout << "Usage: OAStopDetection TRACE.json\n";
        return argc == 1 ? 0 : 1;
    }
    std::ifstream input(argv[1]);
    Json::Value trace;
    Json::CharReaderBuilder reader;
    reader["failIfExtra"] = true;
    std::string errors;
    if (!input || !Json::parseFromStream(reader, input, &trace, &errors) || !trace.isObject()) {
        std::cerr << "Supply a vehicle trace JSON object.\n";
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
        result = sdk.detect_oa_stops(trace);
        if (result == 0)
            std::cout << sdk.get_json_resp()["stops"].size() << " detected stops\n";
        else
            std::cerr << "Stop detection failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
