#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool list = (action == "platform-fields" || action == "fields") && argc == 2;
    const bool history = action == "history" && (argc == 2 || argc == 3);
    const bool bodyAction = (action == "archive" || action == "search-platform" || action == "groups" || action == "create-field") && argc == 3;
    const bool update = action == "update-field" && argc == 4;
    const bool remove = action == "delete-field" && argc == 3;
    const bool assign = action == "assign-profile" && argc == 4;
    if (!(list || history || bodyAction || update || remove || assign)) {
        std::cout << "Usage: OrdersV5 archive BODY.json | search-platform BODY.json | groups BODY.json | history [OPTIONS.json] | platform-fields | fields | create-field BODY.json | update-field UUID BODY.json | delete-field UUID\n"
                  << "       OrdersV5 assign-profile PROFILE_ID GROUP_ID\n"
                  << "Set ROUTE4ME_API_KEY. assign-profile changes the order group. Field writes change platform field definitions.\n";
        return argc == 1 ? 0 : 2;
    }
    if ((update || remove) && !*argv[2]) {
        std::cerr << "Supply a nonempty custom field UUID\n";
        return 2;
    }
    Json::Value data(Json::objectValue);
    if (bodyAction || update || (history && argc == 3)) {
        std::ifstream input(argv[update ? 3 : 2]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "Supply one unambiguous JSON object\n";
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
        if (action == "archive") result = sdk.get_archived_orders_v5(data);
        else if (action == "search-platform") result = sdk.search_orders_platform(data);
        else if (action == "groups") result = sdk.get_order_groups_v5(data);
        else if (assign) result = sdk.assign_optimization_profile_to_order_group_v5(argv[2], argv[3]);
        else if (history) result = sdk.get_order_history_v5(data);
        else if (action == "platform-fields") result = sdk.get_order_platform_custom_fields();
        else if (action == "fields") result = sdk.get_order_custom_fields_v5();
        else if (action == "create-field") result = sdk.create_order_platform_custom_field(data);
        else if (update) result = sdk.update_order_platform_custom_field(argv[2], data);
        else result = sdk.delete_order_platform_custom_field(argv[2]);
        if (result == 0 && assign) std::cout << "Order group assignment request submitted\n";
        else if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Order request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
