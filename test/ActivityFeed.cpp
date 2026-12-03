#include <cstdlib>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string mode = argc > 1 ? argv[1] : "";
    if (!(((mode == "list" || mode == "account") && argc == 2) || (mode == "type" && argc == 3) ||
          (mode == "route" && argc == 4) || (mode == "log" && argc == 5))) {
        std::cout << "Usage: ActivityFeed account | list | type TYPE | route ROUTE_ID TYPE | log ROUTE_ID TYPE MESSAGE\n"
                  << "Set ROUTE4ME_API_KEY before running. The log mode creates an activity.\n";
        return argc == 1 ? 0 : 1;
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
        if (mode == "account") {
            result = sdk.get_account_activities();
        } else if (mode == "list") {
            result = sdk.get_activity_feed();
        } else if (mode == "log") {
            result = sdk.log_activity(argv[2], argv[3], argv[4]);
        } else {
            Json::Value filters(Json::objectValue);
            filters["limit"] = 10;
            filters["offset"] = 0;
            filters["activity_type"] = argv[mode == "route" ? 3 : 2];
            if (mode == "route")
                filters["route_id"] = argv[2];
            result = sdk.get_activity_feed(filters);
        }
        if (result == 0)
            std::cout << Json::StyledWriter().write(sdk.get_json_resp());
        else
            std::cerr << "Activity feed request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
