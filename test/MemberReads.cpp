#include <charconv>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

namespace {
bool readNonnegative(std::string_view text, int& value)
{
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    return result.ec == std::errc() && result.ptr == end && value >= 0;
}
}

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    int limit = 0, offset = 0;
    const bool single = action == "get" && argc == 3 && *argv[2];
    const bool page = action == "page" && argc == 4 &&
        readNonnegative(argv[2], limit) && readNonnegative(argv[3], offset);
    if (!(single || page || (action == "subusers" && argc == 2))) {
        std::cout << "Usage: MemberReads get MEMBER_ID | page LIMIT OFFSET | subusers\n";
        return argc == 1 ? 0 : 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to read members.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (single) result = sdk.get_user_v4(argv[2]);
        else if (page) result = sdk.get_users_page_v4(limit, offset);
        else result = sdk.get_subusers();
        if (result == 0) {
            const auto& data = sdk.get_json_resp();
            if (single && data.isObject() && data.isMember("member_id") &&
                (data["member_id"].isIntegral() || data["member_id"].isString()))
                std::cout << "Member " << data["member_id"].asString() << '\n';
            else
                std::cout << "Response entries: " << data.size() << '\n';
        } else {
            std::cerr << "Member read failed with SDK error " << result << '\n';
        }
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
