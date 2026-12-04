#include <charconv>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool list = action == "list" && (argc == 2 || argc == 3);
    const bool types = action == "types" && argc == 2;
    const bool type = action == "type" && argc == 3;
    const bool read = action == "get" && argc == 3 && *argv[2];
    const bool remove = action == "delete" && argc == 3 && *argv[2];
    const bool create = action == "create" && argc == 3;
    const bool update = action == "update" && argc == 4 && *argv[2];
    if (!list && !types && !type && !read && !remove && !create && !update) {
        std::cout << "Usage: Facilities list [OPTIONS.json] | types | type TYPE_ID\n"
                     "       Facilities get|delete FACILITY_ID\n"
                     "       Facilities create DATA.json\n"
                     "       Facilities update FACILITY_ID DATA.json\n"
                     "Set ROUTE4ME_API_KEY. Create, update and delete change records.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Int64 typeId = 0;
    if (type) {
        const std::string value(argv[2]);
        const auto parsed = std::from_chars(value.data(), value.data() + value.size(), typeId);
        if (parsed.ec != std::errc() || parsed.ptr != value.data() + value.size() || typeId <= 0) {
            std::cerr << "Supply a positive integer facility type ID.\n";
            return 1;
        }
    }
    Json::Value data(Json::objectValue);
    if (create || update || (list && argc == 3)) {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        std::ifstream input(argv[update ? 3 : 2]);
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
        if (list) result = sdk.get_facilities_v5(data);
        else if (types) result = sdk.get_facility_types_v5();
        else if (type) result = sdk.get_facility_type_v5(typeId);
        else if (read) result = sdk.get_facility_v5(argv[2]);
        else if (remove) result = sdk.delete_facility_v5(argv[2]);
        else if (create) result = sdk.create_facility_v5(data);
        else result = sdk.update_facility_v5(argv[2], data);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Facility operation failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
