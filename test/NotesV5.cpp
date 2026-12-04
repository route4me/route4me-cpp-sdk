#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

namespace {
bool readObject(const char* path, Json::Value& value)
{
    std::ifstream input(path);
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    return input && Json::parseFromStream(reader, input, &value, &errors) && value.isObject();
}
}

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool create = action == "create" && argc == 3;
    const bool bulk = action == "bulk-create" && argc == 3;
    const bool get = action == "get" && argc == 3 && *argv[2];
    const bool update = action == "update" && argc == 4 && *argv[2];
    const bool remove = action == "delete" && argc == 3 && *argv[2];
    const bool route = action == "route" && (argc == 3 || argc == 4) && *argv[2];
    const bool destination = action == "destination" && (argc == 3 || argc == 4) && *argv[2];
    const bool types = action == "custom-types" && argc == 2;
    const bool createType = action == "create-custom-type" && argc == 3;
    if (!create && !bulk && !get && !update && !remove && !route && !destination && !types && !createType) {
        std::cout << "Usage: NotesV5 create|bulk-create|create-custom-type BODY.json\n"
                     "       NotesV5 get|delete NOTE_ID\n"
                     "       NotesV5 update NOTE_ID BODY.json\n"
                     "       NotesV5 route ROUTE_ID [QUERY.json]\n"
                     "       NotesV5 destination DESTINATION_ID [QUERY.json]\n"
                     "       NotesV5 custom-types\n"
                     "Create, bulk-create, update, delete and create-custom-type write data.\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value body(Json::objectValue), query(Json::objectValue);
    if ((create || bulk || createType || update) && !readObject(argv[update ? 3 : 2], body)) {
        std::cerr << "Supply a JSON body object\n";
        return 1;
    }
    if ((route || destination) && argc == 4 && !readObject(argv[3], query)) {
        std::cerr << "Supply a JSON query object\n";
        return 1;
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
        if (create) result = sdk.create_note_v5(body);
        else if (bulk) result = sdk.bulk_create_notes_v5(body);
        else if (get) result = sdk.get_note_v5(argv[2]);
        else if (update) result = sdk.update_note_v5(argv[2], body);
        else if (remove) result = sdk.delete_note_v5(argv[2]);
        else if (route) result = sdk.get_notes_by_route_v5(argv[2], query);
        else if (destination) result = sdk.get_notes_by_destination_v5(argv[2], query);
        else if (types) result = sdk.get_notes_custom_types_v5();
        else result = sdk.create_notes_custom_type_v5(body);
        if (result != 0) std::cerr << "Note request failed (SDK code " << result << ")\n";
        else if (bulk && sdk.get_json_resp().get("async", false).asBool())
            std::cout << "Bulk note request accepted asynchronously; completion was not polled.\n";
        else if (create || bulk || update || remove || createType)
            std::cout << "Note request succeeded.\n";
        else std::cout << sdk.get_json_resp().toStyledString();
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
