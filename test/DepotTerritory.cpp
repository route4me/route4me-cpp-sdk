#include <charconv>
#include <cstdlib>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string command = argc > 1 ? argv[1] : "";
    const bool get = command == "get" && argc == 3;
    const bool create = command == "create" && (argc == 3 || argc == 4);
    if (!get && !create) {
        std::cout << "Usage: DepotTerritory get PAGE\n"
                     "       DepotTerritory create VENDORS_TEXT [STORES_TEXT]\n"
                     "PAGE is a signed 64-bit integer, passed through without a range limit.\n"
                     "Set ROUTE4ME_API_KEY. Writes the raw response to stdout.\n";
        return argc == 1 ? 0 : 1;
    }
    const std::string text(argv[2]);
    Json::Int64 page = 0;
    if (get) {
        const auto parsed = std::from_chars(text.data(), text.data() + text.size(), page);
        if (parsed.ec != std::errc() || parsed.ptr != text.data() + text.size()) {
            std::cerr << "Supply a signed 64-bit integer page.\n";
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
        const std::string stores = argc == 4 ? argv[3] : "";
        result = get ? sdk.get_depot_territory(page)
                     : sdk.create_depot_territory(text, argc == 4 ? &stores : nullptr);
        if (result == 0) {
            const auto& bytes = sdk.get_raw_resp();
            std::cout.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        } else std::cerr << "Territory request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
