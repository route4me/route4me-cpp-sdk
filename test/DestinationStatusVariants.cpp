#include <charconv>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view command = argc > 1 ? argv[1] : "";
    const bool visited = command == "visited-action" && argc == 6;
    const bool visitedPut = command == "visited-put" && (argc == 4 || argc == 5);
    const bool visitedGet = command == "visited-get" && (argc == 5 || argc == 6);
    const bool departed = command == "departed-get" && (argc == 5 || argc == 6);
    if (!(visited || visitedPut || visitedGet || departed) || !*argv[2] || !*argv[3] ||
        (!visitedPut && std::string_view(argv[4]) != "true" && std::string_view(argv[4]) != "false")) {
        std::cout << "Usage: DestinationStatusVariants visited-action ROUTE_ID ADDRESS_ID true|false MEMBER_ID\n"
                  << "       DestinationStatusVariants visited-put ROUTE_ID ADDRESS_ID [MEMBER_ID]\n"
                  << "       DestinationStatusVariants departed-get ROUTE_ID ADDRESS_ID true|false [MEMBER_ID]\n"
                  << "       DestinationStatusVariants visited-get ROUTE_ID ADDRESS_ID true|false [MEMBER_ID]\n"
                  << "Set ROUTE4ME_API_KEY. Each action changes destination status once.\n";
        return argc == 1 ? 0 : 2;
    }
    Json::Int64 member = 0;
    if (argc == 6 || (visitedPut && argc == 5)) {
        const std::string_view value(argv[argc - 1]);
        const auto parsed = std::from_chars(value.data(), value.data() + value.size(), member);
        if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() || (visitedPut && member < 0)) {
            std::cerr << "Supply an integer member ID\n";
            return 2;
        }
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "ROUTE4ME_API_KEY is required\n";
        return 2;
    }
    const bool flag = !visitedPut && std::string_view(argv[4]) == "true";
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (visited) result = sdk.mark_address_visited_action(argv[2], argv[3], flag, member);
        else if (visitedPut) result = sdk.mark_address_visited_put(argv[2], argv[3], member);
        else if (visitedGet)
            result = argc == 6 ? sdk.mark_address_visited_get(argv[2], argv[3], flag, member) :
                                 sdk.mark_address_visited_get(argv[2], argv[3], flag);
        else
            result = argc == 6 ? sdk.mark_address_departed_get(argv[2], argv[3], flag, member) :
                                 sdk.mark_address_departed_get(argv[2], argv[3], flag);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Destination status change failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
