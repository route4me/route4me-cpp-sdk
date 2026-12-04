#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc < 5 || !*argv[1] || !*argv[2] || !*argv[3] ||
        (std::string_view(argv[4]) != "true" && std::string_view(argv[4]) != "false")) {
        std::cout << "Usage: RouteExport ROUTE_ID OUTPUT_FILE FORMAT ALL_CUSTOM_FIELDS [COLUMN ...]\n"
                     "Use true or false for ALL_CUSTOM_FIELDS. A successful export overwrites OUTPUT_FILE.\n";
        return argc == 1 ? 0 : 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to run this example.\n";
        return 1;
    }
    std::vector<std::string> columns(argv + 5, argv + argc);
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        result = sdk.export_route_v5(argv[1], argv[3], std::string_view(argv[4]) == "true", columns);
        if (result == 0) {
            const auto bytes = sdk.get_raw_resp();
            std::ofstream output(argv[2], std::ios::binary);
            output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            output.close();
            if (!output) {
                std::cerr << "Could not write the export file.\n";
                result = 1;
            }
        } else {
            std::cerr << "Route export failed with SDK error " << result << '\n';
        }
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
