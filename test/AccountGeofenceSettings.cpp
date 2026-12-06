#include <route4me.h>
#include <cstdlib>
#include <iostream>
#include <string_view>

int main(int argc, char** argv)
{
    if (argc != 5 || std::string_view(argv[1]) != "set") {
        std::cout << "Usage: AccountGeofenceSettings set TYPE SIZE TIME_ON_SITE\n";
        return argc == 1 ? 0 : 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to update the account geofence settings.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me client(key);
        result = client.update_account_geofence_settings(argv[2], argv[3], argv[4]);
    }
    CRoute4Me::cleanup();
    if (result == 0)
        std::cout << "The geofence settings request received an HTTP success response.\n";
    else
        std::cerr << "Geofence settings request failed with SDK error " << result << '\n';
    return result == 0 ? 0 : 1;
}
