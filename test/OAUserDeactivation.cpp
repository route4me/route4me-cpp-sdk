#include <cstdlib>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const std::string role = argc > 2 ? argv[2] : "";
    const bool known_role = role == "admin" || role == "affiliate" ||
                            role == "participant" || role == "vendor";
    if (action != "deactivate" || argc != 4 || !known_role || !*argv[3]) {
        std::cout << "Usage: OAUserDeactivation deactivate {admin|affiliate|participant|vendor} USER_ID\n"
                  << "Set ROUTE4ME_API_KEY. The selected action sends one deactivation request.\n";
        return argc == 1 ? 0 : 1;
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
        if (role == "admin")
            result = sdk.deactivate_oa_user_admin(argv[3]);
        else if (role == "affiliate")
            result = sdk.deactivate_oa_user_affiliate(argv[3]);
        else if (role == "participant")
            result = sdk.deactivate_oa_participant(argv[3]);
        else
            result = sdk.deactivate_oa_user_vendor(argv[3]);

        if (result == 0)
            std::cout << "OA user deactivation request completed.\n";
        else
            std::cerr << "OA user deactivation failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
