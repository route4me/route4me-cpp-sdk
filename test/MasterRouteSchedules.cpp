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
    const bool listDefinitions = action == "list-definitions" && argc == 2;
    const bool createDefinition = action == "create-definition" && argc == 3;
    const bool deleteDefinition = action == "delete-definition" && argc == 4 && *argv[2] &&
        (std::string(argv[3]) == "keep-routes" || std::string(argv[3]) == "delete-routes");
    const bool copies = action == "get-copies" && argc == 3;
    if (!master && !schedule && !copy && !listDefinitions && !createDefinition && !deleteDefinition && !copies) {
        std::cout << "Usage: MasterRouteSchedules master DATA.json | schedule DATA.json | is-copy ROUTE_ID\n"
                     "       MasterRouteSchedules list-definitions | create-definition DATA.json | get-copies SELECTION.json\n"
                     "       MasterRouteSchedules delete-definition SCHEDULE_ID keep-routes|delete-routes\n"
                     "Set ROUTE4ME_API_KEY. Creation and deletion actions change recurring route records.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value data;
    if (master || schedule || createDefinition || copies) {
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
        else if (listDefinitions) result = sdk.get_schedules();
        else if (createDefinition) result = sdk.create_schedule(data);
        else if (deleteDefinition) result = sdk.delete_schedule(argv[2], std::string(argv[3]) == "delete-routes");
        else if (copies) result = sdk.get_scheduled_route_copies(data);
        else result = sdk.check_scheduled_route_copy(argv[2]);
        if (result != 0) std::cerr << "Recurring route request failed with SDK error " << result << '\n';
        else if (copy) std::cout << "Scheduled route copy: " << (sdk.get_json_resp()["status"].asBool() ? "true" : "false") << '\n';
        else if (listDefinitions || copies) std::cout << sdk.get_json_resp().toStyledString();
        else std::cout << "Service reported success. No follow-up request was made.\n";
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
