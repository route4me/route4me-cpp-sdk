#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    if (!(((action == "get" || action == "delete" || action == "delete-many" ||
            action == "search" || action == "create-for-member") && argc == 3) || (action == "update" && argc == 4))) {
        std::cout << "Usage: AddressBookOperations get ID | update ID CONTACT.json |\n"
                  << "  delete ID | delete-many IDS.json | search FILTERS.json | create-for-member CONTACT.json\n"
                  << "Set ROUTE4ME_API_KEY. Create, update and delete actions change stored contacts.\n";
        return argc == 1 ? 0 : 1;
    }
    if ((action == "get" || action == "update" || action == "delete") && !*argv[2]) {
        std::cerr << "Supply a nonempty contact ID.\n";
        return 1;
    }
    Json::Value data;
    if (action == "update" || action == "delete-many" || action == "search" || action == "create-for-member") {
        std::ifstream input(argv[argc - 1]);
        Json::CharReaderBuilder reader;
        reader["failIfExtra"] = true;
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) ||
            (action == "delete-many" ? !data.isArray() : !data.isObject())) {
            std::cerr << "Supply a JSON array for delete-many or a JSON object for the contact or filters.\n";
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
        else if (action == "create-for-member")
            result = sdk.create_address_book_contact_for_member_v4(data);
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
