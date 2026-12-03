#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    if (!((action == "event" && argc == 3 && *argv[2]) ||
          (action == "list" && (argc == 2 || argc == 3)))) {
        std::cout << "Usage: OAActivityFeed event EVENT_ID | list [FILTERS.json]\n"
                  << "Set ROUTE4ME_API_KEY. Both actions read events without changing visibility.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value filters(Json::objectValue);
    if (action == "list" && argc == 3) {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        std::ifstream input(argv[2]);
        if (!input || !Json::parseFromStream(reader, input, &filters, &errors) || !filters.isObject()) {
            std::cerr << "Supply one JSON filter object.\n";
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
        result = action == "event" ? sdk.get_oa_activity_event(argv[2]) : sdk.get_oa_activity_feed(filters);
        if (result == 0)
            std::cout << Json::StyledWriter().write(sdk.get_json_resp());
        else
            std::cerr << "OA activity request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
