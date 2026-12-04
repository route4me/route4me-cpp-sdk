#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const char* type = nullptr;
    if (action == "elapsed") type = "certain_number_of_total_elapsed_time";
    else if (action == "locations") type = "certain_number_of_locations";
    else if (action == "service") type = "certain_number_of_service_time";
    else if (action == "travel") type = "certain_number_of_travel_time";
    else if (action == "time-of-day") type = "approximate_time_of_day";
    if (argc != 3 || (action != "insert" && !type)) {
        std::cout << "Usage: RouteBreaks insert|elapsed|locations|service|travel|time-of-day BODY.json\n"
                     "This writes route breaks. Supply an explicit replace_existing_breaks boolean.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value data;
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    std::ifstream input(argv[2]);
    if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
        std::cerr << "Supply a JSON body object\n";
        return 1;
    }
    if (type) {
        if (!data.isMember("breaks") || !data["breaks"].isArray() || data["breaks"].empty()) {
            std::cerr << "Supply a nonempty breaks array for the selected example\n";
            return 1;
        }
        for (const auto& entry : data["breaks"]) {
            if (!entry.isObject() || !entry.isMember("type") || !entry["type"].isString() || entry["type"].asString() != type) {
                std::cerr << "Break type must match the selected example\n";
                return 1;
            }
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
        result = sdk.insert_route_breaks(data);
        if (result == 0) std::cout << "Service reported successful route break insertion.\n";
        else std::cerr << "Route break insertion failed (SDK code " << result << ")\n";
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
