#include <cstdlib>
#include <fstream>
#include <iostream>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string op = argc > 1 ? argv[1] : "";
    if (argc != 3 || (op != "get" && op != "create" && op != "delete")) {
        std::cout << "Usage: OAReportSettings get USER_ID | create SETTINGS.json | delete USER_ID\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value body;
    if (op == "create") {
        std::ifstream file(argv[2]);
        Json::CharReaderBuilder reader;
        reader["failIfExtra"] = true;
        std::string errors;
        if (!file || !Json::parseFromStream(reader, file, &body, &errors) || !body.isObject()) {
            std::cerr << "Supply a JSON object with user_id and settings.\n";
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
        if (op == "get") result = sdk.get_oa_report_settings(argv[2]);
        else if (op == "create") result = sdk.create_oa_report_settings(body);
        else result = sdk.delete_oa_report_settings(argv[2]);
    }
    CRoute4Me::cleanup();
    if (result) std::cerr << "Report settings request failed with SDK error " << result << '\n';
    else std::cout << "Report settings request completed.\n";
    return result ? 1 : 0;
}
