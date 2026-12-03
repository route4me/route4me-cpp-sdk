#include <cstdlib>
#include <iostream>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::cout << "Usage: ReverseGeocoding LATITUDE,LONGITUDE\n"
                     "Set ROUTE4ME_API_KEY before making a request.\n";
        return argc == 1 ? 0 : 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "ROUTE4ME_API_KEY is required\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me client(key);
        result = client.reverse_geocoding(argv[1], "json");
        if (result == 0)
            std::cout << client.get_json_resp().toStyledString();
        else
            std::cerr << "Reverse geocoding failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
