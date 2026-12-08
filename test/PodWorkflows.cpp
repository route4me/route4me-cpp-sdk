#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool list = action == "list" && (argc == 2 || argc == 3);
    const bool get = action == "get" && argc == 3;
    const bool create = action == "create" && argc == 3;
    const bool update = action == "update" && argc == 4;
    const bool remove = action == "delete" && argc == 3;
    if (!list && !get && !create && !update && !remove) {
        std::cout << "Usage: PodWorkflows list [OPTIONS.json] | get GUID | create WORKFLOW.json | update GUID WORKFLOW.json | delete GUID\n"
                  << "Set ROUTE4ME_API_KEY. create, update and delete perform one explicit write.\n";
        return argc == 1 ? 0 : 2;
    }
    if ((get || update || remove) && !*argv[2]) {
        std::cerr << "Supply a nonempty workflow GUID\n";
        return 2;
    }
    Json::Value data(Json::objectValue);
    if (create || update || (list && argc == 3)) {
        std::ifstream input(argv[update ? 3 : 2]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "Supply a file containing one JSON object\n";
            return 2;
        }
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "ROUTE4ME_API_KEY is required\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (list) result = sdk.get_pod_workflows(data);
        else if (get) result = sdk.get_pod_workflow(argv[2]);
        else if (create) result = sdk.create_pod_workflow(data);
        else if (update) result = sdk.update_pod_workflow(argv[2], data);
        else result = sdk.delete_pod_workflow(argv[2]);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "POD workflow request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
