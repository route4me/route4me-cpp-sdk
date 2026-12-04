#include <charconv>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

static bool parseInteger(std::string_view text, int& result)
{
    const char* end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, result);
    return parsed.ec == std::errc{} && parsed.ptr == end;
}

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool valid = (action == "--list" && argc == 2) ||
                       ((action == "--get-v4" || action == "--delete-v4" || action == "--create-v4") && argc == 3) ||
                       ((action == "--list-v4" || action == "--update-v4" || action == "--contacts-v4") && argc == 4) ||
                       ((action == "--search-v4" || action == "--filter-v5") && (argc == 3 || argc == 4));
    if (!valid) {
        std::cout << "Usage: GetAddressBookGroups --list | --list-v4 OFFSET LIMIT | --get-v4 ID |\n"
                  << "  --create-v4 GROUP.json | --update-v4 ID CHANGES.json | --delete-v4 ID |\n"
                  << "  --contacts-v4 ID FIELDS.json | --search-v4 SEARCH.json [APP_VERSION] | --filter-v5 RULES.json [DISPLAY]\n";
        return argc == 1 ? 0 : 1;
    }
    int offset = 0, limit = 0;
    if (action == "--list-v4" && (!parseInteger(argv[2], offset) || !parseInteger(argv[3], limit) ||
                                  offset < 0 || limit <= 0)) {
        std::cerr << "Supply a nonnegative offset and positive limit.\n";
        return 1;
    }
    Json::Value data;
    if (action == "--create-v4" || action == "--update-v4" || action == "--contacts-v4" || action == "--search-v4" ||
        action == "--filter-v5") {
        std::ifstream input(action == "--search-v4" || action == "--filter-v5" ? argv[2] : argv[argc - 1]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) ||
            (action == "--contacts-v4" ? !data.isArray() : !data.isObject())) {
            std::cerr << "Supply a JSON field array for --contacts-v4 or a JSON object for the selected action.\n";
            return 1;
        }
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to access address book groups.\n";
        return 1;
    }

    CRoute4Me::init();
    int result;
    {
        CRoute4Me client(key);
        if (action == "--list")
            result = client.get_address_book_groups();
        else if (action == "--list-v4")
            result = client.get_address_book_groups_v4(offset, limit);
        else if (action == "--get-v4")
            result = client.get_address_book_group_v4(argv[2]);
        else if (action == "--create-v4")
            result = client.create_address_book_group_v4(data);
        else if (action == "--update-v4")
            result = client.update_address_book_group_v4(argv[2], data);
        else if (action == "--contacts-v4")
            result = client.get_address_book_group_contacts_v4(argv[2], data);
        else if (action == "--search-v4")
            result = client.search_address_book_groups_v4(data, argc == 4 ? argv[3] : nullptr);
        else if (action == "--filter-v5")
            result = client.filter_address_book_groups_v5(data, argc == 4 ? argv[3] : nullptr);
        else
            result = client.delete_address_book_group_v4(argv[2]);
        if (result == 0)
            std::cout << client.get_json_resp().toStyledString();
        else
            std::cerr << "Group request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
