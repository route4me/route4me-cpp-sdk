#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string mode = argc > 1 ? argv[1] : "";
    if (!((mode == "calendar" && (argc == 2 || argc == 3)) ||
          (mode == "list" && argc == 2) ||
          ((mode == "update-schedule" || mode == "update-route") && argc == 4) ||
          ((mode == "delete-route" || mode == "delete-items") && argc == 3))) {
        std::cout << "Usage: RouteSchedules calendar [FILTERS.json] | list |\n"
                  << "  update-schedule ID BODY.json | update-route ID BODY.json |\n"
                  << "  delete-route ID | delete-items ID\n"
                  << "Set ROUTE4ME_API_KEY. Update and delete modes change stored schedules.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value data(Json::objectValue);
    if (argc == 4 || (mode == "calendar" && argc == 3)) {
        std::ifstream input(argv[argc - 1]);
        Json::CharReaderBuilder reader;
        reader["failIfExtra"] = true;
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "The input file must contain one JSON object.\n";
            return 1;
        }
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
        if (mode == "calendar")
            result = sdk.get_schedule_calendar(data);
        else if (mode == "list")
            result = sdk.get_route_schedules();
        else if (mode == "update-schedule")
            result = sdk.update_schedule(argv[2], data);
        else if (mode == "update-route")
            result = sdk.update_route_schedule(argv[2], data);
        else if (mode == "delete-route")
            result = sdk.delete_route_schedule(argv[2]);
        else
            result = sdk.delete_route_schedule_items(argv[2]);
        if (result == 0)
            std::cout << Json::StyledWriter().write(sdk.get_json_resp());
        else
            std::cerr << "Schedule request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
