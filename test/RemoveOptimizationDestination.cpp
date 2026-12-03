#include <cstdlib>
#include <iostream>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 3 || !*argv[1] || !*argv[2]) {
        std::cout << "Usage: RemoveOptimizationDestination OPTIMIZATION_ID ROUTE_DESTINATION_ID\n";
        return argc == 1 ? 0 : 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY before removing a destination.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me client(key);
        result = client.remove_address_from_optimization(argv[2], argv[1]);
        if (result == 0)
            std::cout << client.get_json_resp().toStyledString();
        else
            std::cerr << "Destination removal failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
