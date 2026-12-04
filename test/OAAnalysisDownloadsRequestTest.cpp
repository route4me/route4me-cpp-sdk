#include "SimulatedCurl.h"
#include <iostream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "OA download check failed at line " << __LINE__ << '\n'; return false; } } while (false)
bool check(CRoute4Me& sdk)
{
    const std::string base = "https://oa.route4me.com/api/v1/analysis/";
    response = std::string("A\0B", 3);
    CHECK(sdk.download_oa_analysis_report(5500000000LL, -1, 6000000000LL, "xls") == 0);
    CHECK(captured.url == base + "download/report?api_key=a%26b&format=xls&from_ts=-1&member_id=5500000000&trim_ts=6000000000");
    CHECK(captured.headers == std::vector<std::string>{"Accept: application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"});
    CHECK(captured.method == "GET" && captured.payload.empty() && sdk.get_raw_resp() == response && sdk.get_json_resp().isNull() && detached());
    CHECK(sdk.download_oa_routes_comparison_report("r /&", "csv") == 0);
    CHECK(captured.url == base + "routes_comparison/r%20%2F%26/download/report?analyzed_route_id=r%20%2F%26&api_key=a%26b&format=csv");
    CHECK(captured.headers == std::vector<std::string>{"Accept: text/csv"} && captured.payload.empty() && detached());
    CHECK(sdk.download_oa_analysis_report(1, 2, 3, "pdf") == 0 && captured.headers == std::vector<std::string>{"Accept: application/pdf"});
    const auto before = transfers;
    CHECK(sdk.download_oa_routes_comparison_report("r", "pdf") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.download_oa_routes_comparison_report("", "csv") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.download_oa_analysis_report(1, 2, 3, "") == CRoute4Me::ERR_PARAM && transfers == before);
    status = 404;
    CHECK(sdk.download_oa_routes_comparison_report("r", "xls") == CRoute4Me::ERR_HTTP && detached());
    status = 200;
    response.clear();
    return sdk.download_oa_analysis_report(1, 2, 3, "csv") == 0 && sdk.get_raw_resp().empty() && detached();
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("a&b");
        passed = check(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
