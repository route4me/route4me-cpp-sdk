#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool create = action == "create" && argc == 3;
    const bool update = action == "update" && argc == 4;
    const bool get = action == "get" && argc == 3;
    const bool remove = action == "delete" && argc == 3;
    if (!create && !update && !get && !remove) {
        std::cout << "Usage: CustomersV5 create BODY.json | get CUSTOMER_ID | update CUSTOMER_ID BODY.json | delete CUSTOMER_ID\n"
                  << "Set ROUTE4ME_API_KEY. Create, update and delete change customer records.\n";
        return argc == 1 ? 0 : 2;
    }
    if (!create && !*argv[2]) {
        std::cerr << "Supply a nonempty customer ID\n";
        return 2;
    }
    Json::Value body(Json::objectValue);
    if (create || update) {
        std::ifstream input(argv[update ? 3 : 2]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &body, &errors) || !body.isObject()) {
            std::cerr << "Supply one JSON customer object\n";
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
        if (create) result = sdk.create_customer_v5(body);
        else if (update) result = sdk.update_customer_v5(argv[2], body);
        else if (get) result = sdk.get_customer_v5(argv[2]);
        else result = sdk.delete_customer_v5(argv[2]);
        if (result == 0) std::cout << "Customer request succeeded\n";
        else std::cerr << "Customer request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
