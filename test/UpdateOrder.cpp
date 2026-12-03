#include <cstdlib>
#include <fstream>
#include <iostream>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::cout << "Usage: UpdateOrder ORDER_JSON_FILE\n";
        return argc == 1 ? 0 : 1;
    }
    std::ifstream input(argv[1]);
    Json::CharReaderBuilder reader;
    reader["failIfExtra"] = true;
    Json::Value order;
    std::string errors;
    if (!input || !Json::parseFromStream(reader, input, &order, &errors) ||
        !order.isObject() || !order["order_id"].isUInt64() || order["order_id"].asUInt64() == 0) {
        std::cerr << "Supply a JSON order object with a positive numeric order_id.\n";
        return 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to update the order.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me client(key);
        result = client.update_order(0, order);
        if (result == 0)
            std::cout << client.get_json_resp().toStyledString();
        else
            std::cerr << "Order update failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
