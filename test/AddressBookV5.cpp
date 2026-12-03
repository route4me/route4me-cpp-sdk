#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>
#include "AddressBookSearchRemoval.h"

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    if (!(((action == "get" || action == "get-many" || action == "delete-many" ||
            action == "delete-areas" || action == "search" || action == "delete-searched") && argc == 3) ||
          (action == "update" && argc == 4))) {
        std::cout << "Usage: AddressBookV5 get ID | get-many IDS.json | update ID CONTACT.json |\n"
                  << "  delete-many IDS.json | delete-areas FILTER.json | search FILTERS.json |\n"
                  << "  delete-searched FILTERS.json\n"
                  << "Search actions require explicit offset and positive limit; only that page is processed.\n"
                  << "Set ROUTE4ME_API_KEY. Update and delete actions change stored contacts.\n"
                  << "A deletion status of 202 means queued, not completed.\n";
        return argc == 1 ? 0 : 1;
    }
    if ((action == "get" || action == "update") && !*argv[2]) {
        std::cerr << "Supply a nonempty contact ID.\n";
        return 1;
    }
    Json::Value data;
    if (action != "get") {
        std::ifstream input(argv[argc - 1]);
        Json::CharReaderBuilder reader;
        reader["failIfExtra"] = true;
        std::string errors;
        const bool ids = action == "get-many" || action == "delete-many";
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) ||
            (ids ? !data.isArray() : !data.isObject())) {
            std::cerr << "Supply a JSON ID array for get-many/delete-many, or an object for other actions.\n";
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
        Json::ArrayIndex matches = 0;
        if (action == "get")
            result = sdk.get_address_book_contact_v5(argv[2]);
        else if (action == "get-many")
            result = sdk.get_address_book_contacts_by_ids_v5(data);
        else if (action == "update")
            result = sdk.update_address_book_contact_v5(argv[2], data);
        else if (action == "delete-many")
            result = sdk.remove_address_book_contacts_by_ids_v5(data);
        else if (action == "search")
            result = sdk.search_address_book_contacts_v5(data);
        else if (action == "delete-searched")
            result = address_book_example::remove_searched_page(sdk, data, matches);
        else
            result = sdk.remove_address_book_contacts_by_areas_v5(data);
        if (result == 0 && action == "delete-searched" && matches == 0)
            std::cout << "No matching contacts on the selected page; no deletion submitted.\n";
        else if (result == 0)
            std::cout << Json::StyledWriter().write(sdk.get_json_resp());
        else
            std::cerr << "V5 address book request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
