#include <charconv>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

namespace {
bool integer(std::string_view text, Json::Value& value)
{
    if (text.empty()) return false;
    if (text.front() == '-') {
        Json::Int64 number;
        const auto result = std::from_chars(text.data(), text.data() + text.size(), number);
        if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) return false;
        value = number;
    } else {
        Json::UInt64 number;
        const auto result = std::from_chars(text.data(), text.data() + text.size(), number);
        if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) return false;
        value = number;
    }
    return true;
}
}

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool list = action == "list" && argc == 5;
    const bool single = action == "get" && (argc == 4 || argc == 6);
    if (!list && !single) {
        std::cout << "Usage: OADetectedRoutes list MEMBER_ID FROM TO | get MEMBER_ID INTERNAL_ROUTE_ID [FROM TO]\n"
                  << "Member IDs and timestamps are integers. Set ROUTE4ME_API_KEY for one OA read.\n";
        return argc == 1 ? 0 : 2;
    }
    Json::Value member, timestamps(Json::objectValue);
    if (!integer(argv[2], member) || (single && !*argv[3])) {
        std::cerr << "Supply an integer member ID and a nonempty internal route ID for get\n";
        return 2;
    }
    if (list || argc == 6) {
        const int first = list ? 3 : 4;
        if (!integer(argv[first], timestamps["timestamp_from"]) ||
            !integer(argv[first + 1], timestamps["timestamp_to"])) {
            std::cerr << "Supply integer timestamps\n";
            return 2;
        }
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "ROUTE4ME_API_KEY is required\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        result = list ? sdk.get_oa_detected_routes(member, timestamps) :
                        sdk.get_oa_detected_route(member, argv[3], timestamps);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Detected-route request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
