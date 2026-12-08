#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool rename = action == "rename" && argc == 4;
    const bool exportFile = action == "export" && argc == 5;
    if (!rename && !exportFile) {
        std::cout << "Usage: LegacyRouteForms rename ROUTE_ID NAME | export ROUTE_ID FORMAT OUTPUT_FILE\n"
                  << "Set ROUTE4ME_API_KEY. rename changes the route name; export writes the returned file.\n";
        return argc == 1 ? 0 : 2;
    }
    if (!*argv[2] || !*argv[3] || (exportFile && !*argv[4])) {
        std::cerr << "Supply nonempty arguments\n";
        return 2;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        result = rename ? sdk.rename_route(argv[2], argv[3]) : sdk.export_route_legacy(argv[2], argv[3]);
        if (result != 0) std::cerr << "Route form request failed: " << result << '\n';
        else if (rename) std::cout << "Route renamed\n";
        else {
            std::ofstream output(argv[4], std::ios::binary);
            const auto& bytes = sdk.get_raw_resp();
            output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            output.close();
            if (!output) { std::cerr << "Cannot write the export file\n"; result = 1; }
            else std::cout << "Export saved\n";
        }
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
