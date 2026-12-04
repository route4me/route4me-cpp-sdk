#include <charconv>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

namespace {
bool number(std::string_view arg, Json::Int64& value)
{
    const char* end = arg.data() + arg.size();
    auto result = std::from_chars(arg.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end;
}
}

int main(int argc, char** argv)
{
    const std::string_view operation = argc > 1 ? argv[1] : "";
    const bool member = operation == "member" && argc == 6;
    if (!member && !(operation == "compare" && argc == 4)) {
        std::cout << "Usage: OAAnalysisDownloads member MEMBER_ID FROM_TS TRIM_TS csv|xls|pdf\n"
                  << "       OAAnalysisDownloads compare ANALYZED_ROUTE_ID csv|xls\n";
        return argc == 1 ? 0 : 2;
    }
    Json::Int64 id = 0, from = 0, until = 0;
    if (member && !(number(argv[2], id) && number(argv[3], from) && number(argv[4], until))) {
        std::cerr << "Supply integer member and timestamp values.\n";
        return 2;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to download the report.\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        result = member ? sdk.download_oa_analysis_report(id, from, until, argv[5]) :
                          sdk.download_oa_routes_comparison_report(argv[2], argv[3]);
        if (result == 0) std::cout << sdk.get_raw_resp().size() << " bytes downloaded\n";
        else std::cerr << "Report download failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result ? 1 : 0;
}
