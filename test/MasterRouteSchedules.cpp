#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool master = action == "master" && argc == 3;
    const bool schedule = action == "schedule" && argc == 3;
    const bool copy = action == "is-copy" && argc == 3 && *argv[2];
    if (!master && !schedule && !copy) {
        std::cout << "Usage: MasterRouteSchedules master DATA.json | schedule DATA.json | is-copy ROUTE_ID\n"
                     "Set ROUTE4ME_API_KEY. Master and schedule actions create recurring route records.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value data;
    if (master || schedule) {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        std::ifstream input(argv[2]);
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "Supply one JSON object.\n";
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
        if (master) result = sdk.create_master_route(data);
        else if (schedule) result = sdk.create_route_schedule(data);
        else result = sdk.check_scheduled_route_copy(argv[2]);
        if (result != 0) std::cerr << "Recurring route request failed with SDK error " << result << '\n';
        else if (copy) std::cout << "Scheduled route copy: " << (sdk.get_json_resp()["status"].asBool() ? "true" : "false") << '\n';
        else std::cout << "Service reported success. No follow-up request was made.\n";
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
