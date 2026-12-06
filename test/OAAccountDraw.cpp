#include <charconv>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

namespace {
bool parse_integer(std::string_view text, Json::Int64& value)
{
    if (text.starts_with('+')) {
        text.remove_prefix(1);
        if (text.empty() || text.front() == '-') return false;
    }
    const char* end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, value);
    return parsed.ec == std::errc{} && parsed.ptr == end;
}
}

int main(int argc, char** argv)
{
    const std::string_view resource = argc > 1 ? argv[1] : "";
    const bool participants = resource == "participants";
    if (argc != 6 || (!participants && resource != "connections") || std::string_view(argv[2]) != "draw") {
        std::cout << "Usage: OAAccountDraw {participants|connections} draw START LENGTH DRAW\n";
        return argc == 1 ? 0 : 2;
    }

    Json::Int64 start, length, draw;
    if (!parse_integer(argv[3], start) || !parse_integer(argv[4], length) || !parse_integer(argv[5], draw)) {
        std::cerr << "Supply signed 64-bit decimal integers for start, length and draw.\n";
        return 2;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to read an OA account page.\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        result = participants ? sdk.draw_oa_plain_participants(start, length, draw) :
                                sdk.draw_oa_telematics_connections(start, length, draw);
        if (result == 0)
            std::cout << "Rows returned: " << sdk.get_json_resp()["data"].size() << '\n';
        else
            std::cerr << "OA draw request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
