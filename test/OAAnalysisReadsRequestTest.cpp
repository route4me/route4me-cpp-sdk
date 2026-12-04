#include "SimulatedCurl.h"
#include <iostream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "OA analysis check failed at line " << __LINE__ << '\n'; return false; } } while (false)
bool check(CRoute4Me& sdk)
{
    const std::string base = "https://oa.route4me.com/api/v1/analysis/";
    response = R"({"data":[],"recordsTotal":0})";
    CHECK(sdk.get_oa_analysis_monitoring(0, 20, -1, 5000000000LL) == 0);
    CHECK(captured.url == base + "monitoring?api_key=a%26b&length=20&start=0&ts_from=-1&ts_to=5000000000");
    CHECK(captured.method == "GET" && captured.payload.empty() && detached());
    response = R"({"statistics":{"duration":7000000000},"metadata":{},"extra":null})";
    Json::Value opts(Json::objectValue);
    opts["show_savings"] = 0;
    CHECK(sdk.get_oa_analysis_report("r /&", opts) == 0);
    CHECK(captured.url == base + "report/r%20%2F%26?api_key=a%26b&show_savings=0" && opts["show_savings"].isInt());
    CHECK(sdk.get_json_resp()["statistics"]["duration"].asInt64() == 7000000000LL && sdk.get_json_resp().isMember("extra"));
    CHECK(sdk.get_oa_analyzed_route_summary("..") == 0 && captured.url == base + "route/%2E%2E?api_key=a%26b");
    opts["trim_ts"] = Json::UInt64(9000000000ULL);
    CHECK(sdk.get_oa_member_analysis_summary(5500000000LL, opts) == 0);
    CHECK(captured.url == base + "summary?api_key=a%26b&member_id=5500000000&show_savings=0&trim_ts=9000000000");
    CHECK(sdk.get_oa_original_route_analysis_summary("o/r", opts) == 0);
    CHECK(captured.url == base + "summary/o%2Fr?api_key=a%26b&show_savings=0&trim_ts=9000000000" && detached());
    response = R"({"next":{"show_savings":1}})";
    CHECK(sdk.get_oa_analysis_report("r") == 0);
    CHECK(sdk.get_oa_analysis_report("r", sdk.get_json_resp()["next"]) == 0);
    CHECK(captured.url == base + "report/r?api_key=a%26b&show_savings=1");
    const auto before = transfers;
    CHECK(sdk.get_oa_analysis_report("r", opts) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_oa_analyzed_route_summary("") == CRoute4Me::ERR_PARAM);
    opts["show_savings"] = "1";
    CHECK(sdk.get_oa_member_analysis_summary(1, opts) == CRoute4Me::ERR_PARAM_TP && transfers == before);
    response = R"({"code":"argument.required","error":"missing","details":{}})";
    CHECK(sdk.get_oa_analysis_report("r") == CRoute4Me::ERR_API && sdk.get_json_resp().isMember("details"));
    response = "[]";
    CHECK(sdk.get_oa_member_analysis_summary(1) == CRoute4Me::ERR_JSON);
    status = 403;
    CHECK(sdk.get_oa_analyzed_route_summary("r") == CRoute4Me::ERR_HTTP);
    status = 200;
    response = "{}";
    return sdk.get_oa_original_route_analysis_summary("r") == 0 && detached();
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
