#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool schedule = action == "schedule" && argc == 3;
    const bool route = action == "route" && argc == 3;
    const bool preview = action == "preview" && argc == 5;
    const bool replace = action == "replace" && argc == 4;
    if (!schedule && !route && !preview && !replace) {
        std::cout << "Usage: RecurringScheduleOperations schedule SCHEDULE_UID | route ROUTE_ID | "
                     "preview ROUTE_ID START END | replace ROUTE_ID BODY.json\n"
                     "Set ROUTE4ME_API_KEY. Replace changes the selected route's recurring schedule.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value data;
    if (replace) {
        std::ifstream input(argv[3]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "Supply a JSON object file\n";
            return 1;
        }
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (schedule) result = sdk.get_schedule(argv[2]);
        else if (route) result = sdk.get_route_schedule(argv[2]);
        else if (preview) result = sdk.get_route_schedule_preview(argv[2], argv[3], argv[4]);
        else result = sdk.replace_route_schedule(argv[2], data);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Recurring schedule request failed (SDK code " << result << ")\n";
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
