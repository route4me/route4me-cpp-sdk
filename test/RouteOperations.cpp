#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool list = action == "list" && argc == 2;
    const bool tracking = action == "tracking" && argc == 3;
    const bool get = action == "get-address" && argc == 4;
    const bool removeRoutes = action == "delete-routes" && argc == 3;
    const bool removeDestination = action == "remove-route-destination" && argc == 4;
    const bool update = action == "update" && (argc == 4 || argc == 5);
    const bool address = action == "update-address" && argc == 5;
    const bool resequence = action == "resequence" && (argc == 4 || argc == 5);
    if (!(list || tracking || get || removeRoutes || removeDestination || update || address || resequence)) {
        std::cout << "Usage: RouteOperations list | tracking ROUTE_ID | get-address ROUTE_ID DESTINATION_ID | "
                     "remove-route-destination ROUTE_ID DESTINATION_ID | "
                     "delete-routes COMMA_SEPARATED_IDS | update ROUTE_ID BODY.json [QUERY.json] | "
                     "update-address ROUTE_ID DESTINATION_ID BODY.json | resequence ROUTE_ID CRITERIA [0|1]\n"
                  << "Set ROUTE4ME_API_KEY. Update, resequence, remove and delete actions change account data.\n";
        return argc == 1 ? 0 : 2;
    }
    if ((!list && !*argv[2]) || ((get || removeDestination || address || resequence) && !*argv[3]) ||
        (resequence && argc == 5 && std::string_view(argv[4]) != "0" && std::string_view(argv[4]) != "1")) {
        std::cerr << "Supply nonempty IDs/criteria and a disable-optimization flag of 0 or 1\n";
        return 2;
    }
    Json::Value data(Json::objectValue), options(Json::objectValue);
    auto readObject = [](const char* path, Json::Value& value) {
        std::ifstream input(path);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        return input && Json::parseFromStream(reader, input, &value, &errors) && value.isObject();
    };
    if ((update && (!readObject(argv[3], data) || (argc == 5 && !readObject(argv[4], options)))) ||
        (address && !readObject(argv[4], data))) {
        std::cerr << "Supply one unambiguous JSON object per file\n";
        return 2;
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
        if (list) result = sdk.get_multiple_routes();
        else if (tracking) {
            Json::Value query(Json::objectValue);
            query["route_id"] = argv[2];
            query["device_tracking_history"] = 1;
            result = sdk.get_route(query);
        } else if (get) result = sdk.get_address(argv[2], argv[3]);
        else if (removeRoutes) result = sdk.delete_route(argv[2]);
        else if (removeDestination) result = sdk.remove_route_destination(argv[2], argv[3]);
        else if (update) result = sdk.update_route(argv[2], data, options);
        else if (address) result = sdk.update_address(argv[2], argv[3], data);
        else result = sdk.resequence_route(argv[2], argv[3], argc == 5 && std::string_view(argv[4]) == "1");
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Route operation failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
