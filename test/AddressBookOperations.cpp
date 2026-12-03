#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    if (!(((action == "get" || action == "delete" || action == "delete-many" ||
            action == "search") && argc == 3) || (action == "update" && argc == 4))) {
        std::cout << "Usage: AddressBookOperations get ID | update ID CONTACT.json |\n"
                  << "  delete ID | delete-many IDS.json | search FILTERS.json\n"
                  << "Set ROUTE4ME_API_KEY. Update and delete actions change stored contacts.\n";
        return argc == 1 ? 0 : 1;
    }
    if ((action == "get" || action == "update" || action == "delete") && !*argv[2]) {
        std::cerr << "Supply a nonempty contact ID.\n";
        return 1;
    }
    Json::Value data;
    if (action == "update" || action == "delete-many" || action == "search") {
        std::ifstream input(argv[argc - 1]);
        Json::CharReaderBuilder reader;
        reader["failIfExtra"] = true;
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) ||
            (action == "delete-many" ? !data.isArray() : !data.isObject())) {
            std::cerr << "Supply a JSON array for delete-many or a JSON object for update/search.\n";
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
        if (action == "get")
            result = sdk.get_address_book_contacts(argv[2]);
        else if (action == "update")
            result = sdk.update_address_book_contacts(argv[2], data);
        else if (action == "delete")
            result = sdk.remove_address_book_contacts(argv[2]);
        else if (action == "delete-many")
            result = sdk.remove_address_book_contacts_by_ids(data);
        else
            result = sdk.search_address_book_contacts(data);
        if (result == 0)
            std::cout << Json::StyledWriter().write(sdk.get_json_resp());
        else
            std::cerr << "Address book request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
