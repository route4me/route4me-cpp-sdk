#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool create = action == "create" && argc == 3;
    if (!create && !(action == "list" && argc == 2)) {
        std::cout << "Usage: CustomNoteTypes list | create DEFINITION.json\n";
        return argc == 1 ? 0 : 1;
    }
    Json::Value definition;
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
        result = create ? sdk.create_custom_note_type_v5(definition) : sdk.get_custom_note_types_v5();
        if (result == 0)
            std::cout << sdk.get_json_resp().toStyledString();
        else
            std::cerr << "Custom note type request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
