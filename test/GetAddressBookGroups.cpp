#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 2 || std::string_view(argv[1]) != "--list") {
        std::cout << "Usage: GetAddressBookGroups --list\n";
        return argc == 1 ? 0 : 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to list address book groups.\n";
        return 1;
    }

    CRoute4Me::init();
    int result;
    {
        CRoute4Me client(key);
        result = client.get_address_book_groups();
        if (result == 0)
            std::cout << client.get_json_resp().toStyledString();
        else
            std::cerr << "Group listing failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
