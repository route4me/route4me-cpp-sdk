#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    if (argc != 3 || (action != "assign" && action != "execute")) {
        std::cout << "Usage: VehicleAssignment assign|execute DATA.json\n"
                     "Set ROUTE4ME_API_KEY. These actions change vehicle assignments or execute an order.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value data;
    std::string errors;
    std::ifstream input(argv[2]);
    if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
        std::cerr << "Supply one JSON object.\n";
        return 1;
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
        result = action == "assign" ? sdk.assign_vehicle_v5(data) : sdk.execute_vehicle_order_v5(data);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Vehicle operation failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
