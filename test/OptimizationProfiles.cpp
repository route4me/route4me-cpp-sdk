#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool list = action == "list" && argc == 2;
    const bool read = action == "get" && argc == 3 && *argv[2];
    const bool remove = action == "delete" && argc == 3 && *argv[2];
    const bool create = action == "create" && argc == 3;
    const bool update = action == "update" && argc == 4 && *argv[2];
    const bool saveEntities = action == "save-entities" && argc == 3;
    const bool deleteEntities = action == "delete-entities" && argc == 3;
    if (!list && !read && !remove && !create && !update && !saveEntities && !deleteEntities) {
        std::cout << "Usage: OptimizationProfiles list\n"
                     "       OptimizationProfiles get|delete PROFILE_ID\n"
                     "       OptimizationProfiles create PROFILE.json\n"
                     "       OptimizationProfiles update PROFILE_ID PROFILE.json\n"
                     "       OptimizationProfiles save-entities|delete-entities ITEMS.json\n"
                     "Set ROUTE4ME_API_KEY. Write actions change profile records.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value data;
    if (create || update || saveEntities || deleteEntities) {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        std::ifstream input(argv[update ? 3 : 2]);
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "Supply one JSON object.\n";
            return 1;
        }
        if (saveEntities || deleteEntities) {
            if (!data.isMember("items") || !data["items"].isArray() || data["items"].empty()) {
                std::cerr << "Supply a nonempty items array.\n";
                return 1;
            }
            for (const auto& item : data["items"]) {
                if (!item.isObject()) {
                    std::cerr << "Supply entity objects in items.\n";
                    return 1;
                }
            }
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
        if (list) result = sdk.get_optimization_profiles_v5();
        else if (read) result = sdk.get_optimization_profile_v5(argv[2]);
        else if (remove) result = sdk.delete_optimization_profile_v5(argv[2]);
        else if (create) result = sdk.create_optimization_profile_v5(data);
        else if (update) result = sdk.update_optimization_profile_v5(argv[2], data);
        else if (saveEntities) result = sdk.save_optimization_profile_entities_v5(data);
        else result = sdk.delete_optimization_profile_entities_v5(data);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Optimization profile operation failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
