#include <charconv>
#include <cstdlib>
#include <iostream>
#include <string>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    if (argc != 3 || (action != "directions" && action != "points" && action != "compressed" && action != "street")) {
        std::cout << "Usage: RouteReadVariants directions ROUTE_ID | points ROUTE_ID | compressed ROUTE_ID | street INTEGER_ID\n";
        return argc == 1 ? 0 : 2;
    }
    const std::string id = argv[2];
    int street = 0;
    if (id.empty()) return 2;
    if (action == "street") {
        const auto parsed = std::from_chars(id.data(), id.data() + id.size(), street);
        if (parsed.ec != std::errc() || parsed.ptr != id.data() + id.size() || street < 0) {
            std::cerr << "Supply a nonnegative street ID within the existing int interface\n";
            return 2;
        }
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
        Json::Value query;
        query["route_id"] = id;
        query["route_path_output"] = "Points";
        query["compress_path_points"] = 1;
        result = action == "street" ? sdk.get_street_address(street) : action == "directions" ?
            sdk.get_route_directions(id.c_str(), 1) : action == "points" ? sdk.get_route_path_points(id.c_str(), "Points") : sdk.get_route(query);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Route read failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
