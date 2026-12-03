#include <cstdlib>
#include <iostream>
#include <route4me.h>

int main()
{
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to list v5 avoidance zones.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me client(key);
        result = client.get_avoidance_zones_v5();
        if (result == 0)
            std::cout << client.get_json_resp().toStyledString();
        else
            std::cerr << "Avoidance zone listing failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
