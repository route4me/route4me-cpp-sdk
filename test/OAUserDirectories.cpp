#include <charconv>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

static bool parse_integer(const char* text, Json::Int64& value)
{
    const std::string_view input(text);
    const auto parsed = std::from_chars(input.data(), input.data() + input.size(), value);
    return parsed.ec == std::errc() && parsed.ptr == input.data() + input.size();
}

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool collection = argc == 2 && (action == "admins" || action == "active-admins" ||
        action == "active-affiliates" || action == "inactive-participants");
    const bool affiliates = action == "affiliates" && (argc == 2 || argc == 3);
    const bool participants = action == "participants" && argc >= 2 && argc <= 4;
    const bool single = argc == 3 && (action == "admin" || action == "affiliate" || action == "participant");
    if (!collection && !affiliates && !participants && !single) {
        std::cout << "Usage: OAUserDirectories admins | active-admins | admin ID |\n"
                  << "  affiliates [LIMIT] | active-affiliates | affiliate ID |\n"
                  << "  participants [OFFSET [LIMIT]] | inactive-participants | participant ID\n"
                  << "Set ROUTE4ME_API_KEY. Pagination accepts nonnegative signed 64-bit integers or -1 to omit.\n"
                  << "Prints counts or completion only.\n";
        return argc == 1 ? 0 : 2;
    }
    Json::Int64 offset = -1, limit = -1;
    if ((affiliates && argc == 3 && !parse_integer(argv[2], limit)) ||
        (participants && argc >= 3 && !parse_integer(argv[2], offset)) ||
        (participants && argc == 4 && !parse_integer(argv[3], limit)) || offset < -1 || limit < -1) {
        std::cerr << "Supply nonnegative signed 64-bit integers or -1 to omit pagination.\n";
        return 2;
    }
    if (single && !*argv[2]) {
        std::cerr << "Supply a nonempty user ID.\n";
        return 2;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY for the directory read.\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (action == "admins") result = sdk.get_oa_user_admins();
        else if (action == "active-admins") result = sdk.get_oa_active_user_admins();
        else if (action == "admin") result = sdk.get_oa_user_admin(argv[2]);
        else if (affiliates) result = sdk.get_oa_user_affiliates(limit);
        else if (action == "active-affiliates") result = sdk.get_oa_active_user_affiliates();
        else if (action == "affiliate") result = sdk.get_oa_user_affiliate(argv[2]);
        else if (participants) result = sdk.get_oa_plain_participants(offset, limit);
        else if (action == "inactive-participants") result = sdk.get_oa_inactive_participants();
        else result = sdk.get_oa_participant(argv[2]);
        if (result != 0) {
            std::cerr << "OA directory request failed with SDK error " << result << '\n';
        } else {
            const Json::Value& reply = sdk.get_json_resp();
            if (!single && reply.isObject() && reply["data"].isArray())
                std::cout << "Directory entries returned: " << reply["data"].size() << '\n';
            else
                std::cout << "Directory read completed.\n";
        }
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
