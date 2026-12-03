#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

static int usage()
{
    std::cerr << "Set ROUTE4ME_API_KEY and choose one operation:\n"
              << "  TerritoryOperations update TERRITORY_ID JSON_FILE\n"
              << "  TerritoryOperations create JSON_FILE\n"
              << "  TerritoryOperations status JOB_ID\n"
              << "  TerritoryOperations result JOB_ID\n"
              << "  TerritoryOperations list [0|1]\n"
              << "The create file contains addresses and optional mode and params.\n";
    return 2;
}

int main(int argc, char** argv)
{
    if (argc < 2)
        return usage();
    const std::string operation = argv[1];
    if (!((operation == "update" && argc == 4) ||
          (operation == "create" && argc == 3) ||
          ((operation == "status" || operation == "result") && argc == 3) ||
          (operation == "list" && (argc == 2 || (argc == 3 &&
            (std::string(argv[2]) == "0" || std::string(argv[2]) == "1"))))))
        return usage();

    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "ROUTE4ME_API_KEY is required\n";
        return 2;
    }
    Json::Value data;
    if (operation == "update" || operation == "create") {
        std::ifstream input(argv[operation == "update" ? 3 : 2]);
        Json::CharReaderBuilder reader;
        reader["failIfExtra"] = true;
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "The input file must contain one JSON object\n";
            return 2;
        }
    }

    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (operation == "update")
            result = sdk.update_territory(argv[2], data);
        else if (operation == "create")
            result = sdk.create_automatic_territories_job(data);
        else if (operation == "status")
            result = sdk.get_automatic_territories_job_status(argv[2]);
        else if (operation == "result")
            result = sdk.get_automatic_territories_job_result(argv[2]);
        else
            result = sdk.get_territories(argc == 2 || std::string(argv[2]) == "1");

        if (result == 0)
            std::cout << sdk.get_json_resp().toStyledString();
        else
            std::cerr << "Territory request failed: " << sdk.get_err_msg() << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
