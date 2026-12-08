#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view op = argc > 1 ? argv[1] : "";
    const bool collection = argc == 2 && (op == "docs" || op == "channel" || op == "list");
    const bool paged = (argc == 3 || argc == 4) && (op == "get" || op == "view");
    const bool item = argc == 3 && (op == "download" || op == "routes" || op == "delete");
    if (!(collection || paged || item)) {
        std::cout << "Usage: DepotService docs | channel | list | get JOB_ID [PAGE] | view JOB_ID [PAGE]\n"
                  << "       DepotService download JOB_ID | routes DEPOT_ID | delete JOB_ID\n";
        return argc == 1 ? 0 : 2;
    }
    const bool needs_key = op == "list" || op == "get" || op == "routes" || op == "delete";
    const char* key = needs_key ? std::getenv("ROUTE4ME_API_KEY") : "";
    if (!key || (needs_key && !*key)) {
        std::cerr << "Set ROUTE4ME_API_KEY for this depot operation.\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (op == "docs") result = sdk.get_depot_service_docs();
        else if (op == "channel") result = sdk.get_depot_service_channel();
        else if (op == "list") result = sdk.list_depot_simulation_jobs();
        else if (op == "get") result = sdk.get_depot_simulation_job(argv[2], argc == 4 ? argv[3] : "");
        else if (op == "view") result = sdk.view_depot_simulation_job(argv[2], argc == 4 ? argv[3] : "");
        else if (op == "download") result = sdk.download_depot_simulation_job(argv[2]);
        else if (op == "routes") result = sdk.get_depot_simulation_routes(argv[2]);
        else result = sdk.delete_depot_simulation_job(argv[2]);
        if (result) std::cerr << "Depot operation failed with SDK error " << result << '\n';
        else std::cout << "Depot operation completed.\n";
    }
    CRoute4Me::cleanup();
    return result ? 1 : 0;
}
