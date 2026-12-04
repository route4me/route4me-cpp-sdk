#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

namespace {
bool readJson(const char* path, Json::Value& data, bool array)
{
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    std::ifstream input(path);
    return input && Json::parseFromStream(reader, input, &data, &errors) &&
           (array ? data.isArray() : data.isObject());
}
}

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool create = action == "create" && argc == 3;
    const bool remove = action == "delete" && argc == 3;
    const bool update = action == "update" && argc == 4;
    const bool filtered = action == "update-filter" && argc == 3;
    if (!create && !remove && !update && !filtered) {
        std::cout << "Usage: BatchOrders create ORDERS.json | delete IDS.json\n"
                     "       BatchOrders update IDS.json CHANGES.json\n"
                     "       BatchOrders update-filter SELECTION.json\n"
                     "Set ROUTE4ME_API_KEY. Every action writes orders; filtered updates apply to the supplied selection.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value data, changes;
    if (!readJson(argv[2], data, !filtered) || (update && !readJson(argv[3], changes, false))) {
        std::cerr << "Supply valid JSON arrays for orders/IDs and objects for changes/selection.\n";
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
        if (create) result = sdk.batch_create_orders_v5(data);
        else if (remove) result = sdk.batch_delete_orders_v5(data);
        else if (update) result = sdk.batch_update_orders_v5(data, changes);
        else result = sdk.batch_update_orders_by_filters_v5(data);
        if (result != 0) std::cerr << "Order batch failed with SDK error " << result << '\n';
        else if (update) std::cout << "Returned orders: " << sdk.get_json_resp().size() << '\n';
        else if (sdk.get_json_resp().isMember("async") && sdk.get_json_resp()["async"].asBool())
            std::cout << "Request accepted for asynchronous processing; completion has not been checked.\n";
        else std::cout << "Service reported success. No follow-up request was made.\n";
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
