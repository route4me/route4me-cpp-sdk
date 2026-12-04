#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool arrayAction = action == "activate" || action == "deactivate" || action == "restore" ||
                             action == "delete" || action == "update";
    if (!((arrayAction && argc == 3 && *argv[2]) ||
          (action == "list" && (argc == 3 || argc == 4) && *argv[2]) ||
          ((action == "job-status" || action == "job-result") && argc == 3 && *argv[2]))) {
        std::cout << "Usage: VehicleLifecycle list STATE [QUERY] | activate IDS.json | deactivate IDS.json | "
                     "restore IDS.json | delete IDS.json | update VEHICLES.json | job-status JOB_ID | job-result JOB_ID\n"
                  << "Set ROUTE4ME_API_KEY. Lifecycle actions modify the explicitly listed vehicles.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value data;
    if (arrayAction) {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        std::ifstream input(argv[2]);
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isArray() || data.empty()) {
            std::cerr << "Supply a nonempty JSON array.\n";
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
        if (action == "activate") result = sdk.bulk_activate_vehicles(data);
        else if (action == "deactivate") result = sdk.bulk_deactivate_vehicles(data);
        else if (action == "restore") result = sdk.bulk_restore_vehicles(data);
        else if (action == "delete") result = sdk.bulk_delete_vehicles(data);
        else if (action == "update") result = sdk.bulk_update_vehicles(data);
        else if (action == "job-status") result = sdk.get_vehicle_job_status(argv[2]);
        else if (action == "job-result") result = sdk.get_vehicle_job_result(argv[2]);
        else result = sdk.get_vehicles_by_state(argv[2], argc == 4 ? argv[3] : nullptr);
        if (result == 0)
            std::cout << Json::StyledWriter().write(sdk.get_json_resp());
        else
            std::cerr << "Vehicle request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
