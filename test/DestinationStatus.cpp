#include <charconv>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

static int usage(int result)
{
    std::cout << "Usage: DestinationStatus member-visited|member-departed ROUTE_ID ADDRESS_ID true|false MEMBER_ID\n"
                 "       DestinationStatus detected-visited|detected-departed ROUTE_ID DESTINATION_ID true|false\n";
    return result;
}

int main(int argc, char** argv)
{
    if (argc == 1)
        return usage(0);
    const std::string_view command(argv[1]);
    const bool member = command == "member-visited" || command == "member-departed";
    const bool detected = command == "detected-visited" || command == "detected-departed";
    if ((!member && !detected) || argc != (member ? 6 : 5) || !*argv[2] || !*argv[3])
        return usage(1);
    const std::string_view flag(argv[4]);
    if (flag != "true" && flag != "false")
        return usage(1);
    int member_id = 0;
    if (member) {
        const std::string_view argument(argv[5]);
        const char* end = argument.data() + argument.size();
        const auto parsed = std::from_chars(argument.data(), end, member_id);
        if (parsed.ec != std::errc{} || parsed.ptr != end)
            return usage(1);
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY before changing destination status.\n";
        return 1;
    }
    const bool value = flag == "true";
    CRoute4Me::init();
    int result;
    {
        CRoute4Me client(key);
        if (command == "member-visited")
            result = client.mark_address_visited(argv[2], argv[3], value, member_id);
        else if (command == "member-departed")
            result = client.mark_address_departed(argv[2], argv[3], value, member_id);
        else if (command == "detected-visited")
            result = client.mark_address_detected_visited(argv[2], argv[3], value);
        else
            result = client.mark_address_detected_departed(argv[2], argv[3], value);
        if (result == 0)
            std::cout << client.get_json_resp().toStyledString();
        else
            std::cerr << "Destination status request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
