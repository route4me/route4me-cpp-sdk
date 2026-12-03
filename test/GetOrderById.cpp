#include <cstdlib>
#include <iostream>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 2 || !*argv[1]) {
        std::cout << "Usage: GetOrderById ORDER_ID\n";
        return argc == 1 ? 0 : 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to retrieve the order.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me client(key);
        result = client.get_order(argv[1]);
        if (result == 0)
            std::cout << client.get_json_resp().toStyledString();
        else
            std::cerr << "Order lookup failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
