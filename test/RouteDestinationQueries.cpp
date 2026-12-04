#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool fields = action == "fields" && argc == 2;
    const bool selector = argc == 3 && (action == "get" || action == "label" || action == "order" || action == "columns");
    const bool body = argc == 3 && (action == "list" || action == "sequence" || action == "save-columns");
    if (!fields && !selector && !body) {
        std::cout << "Usage: RouteDestinationQueries get ID | label CODE | order ORDER_UUID | columns CONFIG_KEY | fields | "
                     "list BODY.json | sequence BODY.json | save-columns BODY.json\n"
                  << "Save-columns changes the saved display order; sequence calculates without applying a route update.\n";
        return argc == 1 ? 0 : 2;
    }
    if (selector && !*argv[2]) {
        std::cerr << "Supply a nonempty selector\n";
        return 2;
    }
    Json::Value data;
    if (body) {
        std::ifstream input(argv[2]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "Supply one JSON request object\n";
            return 2;
        }
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (action == "get") result = sdk.get_route_destination_v5(argv[2]);
        else if (action == "label") result = sdk.get_route_destination_by_label_v5(argv[2]);
        else if (action == "order") result = sdk.get_route_destinations_by_order_v5(argv[2]);
        else if (action == "columns") result = sdk.get_route_destination_columns_v5(argv[2]);
        else if (fields) result = sdk.get_route_destination_fields_v5();
        else if (action == "list") result = sdk.get_route_destinations_list_v5(data);
        else if (action == "sequence") result = sdk.get_route_destination_sequence_v5(data);
        else result = sdk.update_route_destination_columns_v5(data);
        if (result != 0) std::cerr << "Destination query failed: " << result << '\n';
        else if (action == "save-columns") std::cout << "Column order saved\n";
        else std::cout << sdk.get_json_resp().toStyledString();
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
