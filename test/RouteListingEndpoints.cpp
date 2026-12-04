#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

namespace {
bool readObject(const char* path, Json::Value& value)
{
    std::ifstream input(path);
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    return input && Json::parseFromStream(reader, input, &value, &errors) && value.isObject();
}
}

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool web = action == "web" && (argc == 2 || argc == 3);
    const bool api = action == "api" && (argc == 3 || argc == 4);
    if (!web && !api) {
        std::cout << "Usage: RouteListingEndpoints web [QUERY.json] | api BODY.json [QUERY.json]\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value body(Json::objectValue), query(Json::objectValue);
    if (api && !readObject(argv[2], body)) {
        std::cerr << "Supply a JSON body object with any desired filters\n";
        return 1;
    }
    if ((web && argc == 3 && !readObject(argv[2], query)) ||
        (api && argc == 4 && !readObject(argv[3], query))) {
        std::cerr << "Supply a JSON query object\n";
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
        result = web ? sdk.get_routes_web_v5(query) : sdk.get_routes_list_v5(body, query);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Route listing failed (SDK code " << result << ")\n";
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
