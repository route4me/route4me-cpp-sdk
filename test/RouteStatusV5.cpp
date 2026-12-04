#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

namespace {
bool readJson(const char* path, Json::Value& value)
{
    std::ifstream input(path);
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    return input && Json::parseFromStream(reader, input, &value, &errors);
}
}

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool read = action == "get" && argc == 3;
    const bool history = action == "history" && (argc == 3 || argc == 4);
    const bool update = action == "update" && argc == 4;
    const bool rollback = action == "rollback" && argc == 3;
    const bool planned = action == "planned" && argc == 3;
    if (!read && !history && !update && !rollback && !planned) {
        std::cout << "Usage: RouteStatusV5 get ROUTE_ID | history ROUTE_ID [OPTIONS.json] | "
                     "update ROUTE_ID BODY.json | rollback ROUTE_ID | planned ROUTE_IDS.json\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value data(Json::objectValue);
    if ((update || (history && argc == 4)) && (!readJson(argv[3], data) || !data.isObject())) {
        std::cerr << "Expected a JSON object file\n";
        return 1;
    }
    if (planned && (!readJson(argv[2], data) || !data.isArray())) {
        std::cerr << "Expected a JSON route ID array file\n";
        return 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (read) result = sdk.get_route_status(argv[2]);
        else if (history) result = sdk.get_route_status_history(argv[2], data);
        else if (update) result = sdk.update_route_status(argv[2], data);
        else if (rollback) result = sdk.rollback_route_status(argv[2]);
        else result = sdk.set_routes_planned(data);
        if (result == 0) std::cout << "Route status request succeeded\n";
        else std::cerr << "Route status request failed (SDK code " << result << ")\n";
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
