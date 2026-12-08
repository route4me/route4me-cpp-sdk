#include <charconv>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

namespace {
bool integer(std::string_view input, Json::Int64& value)
{
    const char* end = input.data() + input.size();
    const auto parsed = std::from_chars(input.data(), end, value);
    return parsed.ec == std::errc{} && parsed.ptr == end;
}
}

int main(int argc, char** argv)
{
    const std::string_view op = argc > 1 ? argv[1] : "";
    const bool monitoring = op == "monitor" && argc == 6;
    const bool single = argc == 3 && (op == "report" || op == "member" || op == "original" || op == "analyzed");
    if (!monitoring && !single) {
        std::cout << "Usage: OAAnalysisReads monitor START LENGTH TS_FROM TS_TO\n"
                  << "       OAAnalysisReads report REPORT_ID | member MEMBER_ID | original ROUTE_ID | analyzed ROUTE_ID\n";
        return argc == 1 ? 0 : 2;
    }
    Json::Int64 numbers[4]{};
    const int count = monitoring ? 4 : op == "member" ? 1 : 0;
    for (int i = 0; i < count; ++i) {
        if (!integer(argv[2 + i], numbers[i])) {
            std::cerr << "Expected an integer argument.\n";
            return 2;
        }
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to read OA analysis data.\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (monitoring) result = sdk.get_oa_analysis_monitoring(numbers[0], numbers[1], numbers[2], numbers[3]);
        else if (op == "report") result = sdk.get_oa_analysis_report(argv[2]);
        else if (op == "member") result = sdk.get_oa_member_analysis_summary(numbers[0]);
        else if (op == "original") result = sdk.get_oa_original_route_analysis_summary(argv[2]);
        else result = sdk.get_oa_analyzed_route_summary(argv[2]);
        if (!result) std::cout << "Analysis response received.\n";
        else std::cerr << "Analysis read failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result ? 1 : 0;
}
