#include <charconv>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool create = (action == "create" || action == "create-v4") && argc == 3;
    const bool list = (action == "list" || action == "list-v4") && argc == 2;
    const bool remove = action == "delete-v4" && argc == 3;
    if (!create && !list && !remove) {
        std::cout << "Usage: CustomNoteTypes list | create DEFINITION.json | list-v4 | create-v4 DEFINITION.json | delete-v4 ID\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value definition;
    Json::Int64 id = 0;
    if (remove) {
        std::string_view input(argv[2]);
        const auto* end = input.data() + input.size();
        const auto parsed = std::from_chars(input.data(), end, id);
        if (parsed.ec != std::errc() || parsed.ptr != end || id <= 0) {
            std::cerr << "Supply a positive integer note type ID.\n";
            return 1;
        }
    }
    if (create) {
        std::ifstream input(argv[2]);
        Json::CharReaderBuilder reader;
        reader["failIfExtra"] = true;
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &definition, &errors) || !definition.isObject()) {
            std::cerr << "Supply one JSON note type definition.\n";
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
        if (remove) result = sdk.delete_custom_note_type_v4(id);
        else if (action == "create-v4") result = sdk.create_custom_note_type_v4(definition);
        else if (action == "list-v4") result = sdk.get_custom_note_types_v4();
        else if (create) result = sdk.create_custom_note_type_v5(definition);
        else result = sdk.get_custom_note_types_v5();
        if (result == 0)
            std::cout << sdk.get_json_resp().toStyledString();
        else
            std::cerr << "Custom note type request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
