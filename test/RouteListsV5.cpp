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
    const bool list = action == "list" && argc >= 2 && argc <= 4;
    const bool page = action == "page" && (argc == 2 || argc == 3);
    const bool fallbackPage = action == "fallback-page" && (argc == 2 || argc == 3);
    const bool fallback = action == "fallback" && (argc == 2 || argc == 3);
    const bool table = action == "datatable" && argc == 3;
    const bool fallbackTable = action == "fallback-datatable" && argc == 3;
    const bool config = action == "config" && argc == 2;
    const bool fallbackConfig = action == "fallback-config" && argc == 2;
    if (!list && !page && !fallbackPage && !fallback && !table && !fallbackTable && !config && !fallbackConfig) {
        std::cout << "Usage: RouteListsV5 list [BODY.json] [QUERY.json]\n"
                     "       RouteListsV5 page|fallback-page|fallback [QUERY.json]\n"
                     "       RouteListsV5 datatable|fallback-datatable BODY.json\n"
                     "       RouteListsV5 config|fallback-config\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value body(Json::objectValue), query(Json::objectValue);
    if (((list && argc >= 3) || table || fallbackTable) && !readObject(argv[2], body)) {
        std::cerr << "Supply a JSON body object\n";
        return 1;
    }
    if ((list && argc == 4 && !readObject(argv[3], query)) ||
        ((page || fallbackPage || fallback) && argc == 3 && !readObject(argv[2], query))) {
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
        if (list) result = sdk.get_routes_v5(body, query);
        else if (page) result = sdk.get_routes_paginated_v5(query);
        else if (fallbackPage) result = sdk.get_routes_fallback_paginated_v5(query);
        else if (fallback) result = sdk.get_routes_fallback_v5(query);
        else if (table) result = sdk.get_route_datatable_v5(body);
        else if (fallbackTable) result = sdk.get_route_fallback_datatable_v5(body);
        else if (config) result = sdk.get_route_datatable_config_v5();
        else result = sdk.get_route_fallback_datatable_config_v5();
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Route list request failed (SDK code " << result << ")\n";
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
