#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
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
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool filter = action == "filter" && (argc == 3 || argc == 4);
    const bool changes = action == "changes" && (argc == 2 || argc == 3);
    if (!(filter || changes)) {
        std::cout << "Usage: OrderFiltering filter BODY.json [OPTIONS.json] | changes [OPTIONS.json]\n"
                  << "Set ROUTE4ME_API_KEY. Each action retrieves one response without following pages or polling.\n";
        return argc == 1 ? 0 : 2;
    }
    Json::Value body(Json::objectValue), options(Json::objectValue);
    if (filter && (!readObject(argv[2], body) || !body["filter"].isObject())) {
        std::cerr << "Supply one unambiguous JSON object containing a filter object\n";
        return 2;
    }
    if ((filter && argc == 4) || (changes && argc == 3)) {
        if (!readObject(argv[filter ? 3 : 2], options)) {
            std::cerr << "Supply one unambiguous JSON options object\n";
            return 2;
        }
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
        result = filter ? sdk.filter_orders(body, options) : sdk.get_order_updates(options);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Order read failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
