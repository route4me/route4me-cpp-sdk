#include "SimulatedCurl.h"
#include <iostream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "Depot service check failed at line " << __LINE__ << '\n'; return false; } } while (false)
bool check(CRoute4Me& sdk)
{
    const std::string base = "https://apps.route4me.com/depots/";
    const std::string api = base + "api/v0.1/";
    const std::string key = "?api_key=test%26key";
    response = R"({"swagger":"2.0","paths":{}})";
    CHECK(sdk.get_depot_service_docs() == 0 && captured.url == base + "docs/" && captured.method == "GET");
    response = R"({"channel":"sample","extra":null})";
    CHECK(sdk.get_depot_service_channel() == 0 && captured.url == api + "channel/" && sdk.get_json_resp().isMember("extra"));
    response = R"([{"id":7000000000}])";
    CHECK(sdk.list_depot_simulation_jobs() == 0 && captured.url == api + "jobs/" + key && sdk.get_json_resp()[0]["id"].asInt64() == 7000000000LL);
    CHECK(sdk.get_depot_simulation_job("j /", "2") == 0 && captured.url == api + "jobs/j%20%2F" + key + "&page=2");
    CHECK(sdk.view_depot_simulation_job("..", "1") == 0 && captured.url == api + "job/view/%2E%2E?page=1" && detached());
    response = R"({"routes":[]})";
    CHECK(sdk.get_depot_simulation_routes("001") == 0 && captured.url == api + "routes/001" + key && captured.payload.empty());
    response = std::string("A\0B", 3);
    CHECK(sdk.download_depot_simulation_job("r/1") == 0 && captured.url == api + "job/download/r%2F1");
    CHECK(captured.headers.empty() && sdk.get_raw_resp() == response && sdk.get_json_resp().isNull() && detached());
    status = 204;
    response.clear();
    CHECK(sdk.delete_depot_simulation_job("j/1") == 0 && captured.url == api + "jobs/j%2F1" + key);
    CHECK(captured.method == "DELETE" && captured.payload.empty() && detached());
    const auto before = transfers;
    CHECK(sdk.get_depot_simulation_job("") == CRoute4Me::ERR_PARAM && sdk.delete_depot_simulation_job("") == CRoute4Me::ERR_PARAM && transfers == before);
    status = 200;
    response = "{}";
    CHECK(sdk.delete_depot_simulation_job("j") == CRoute4Me::ERR_HTTP && sdk.list_depot_simulation_jobs() == CRoute4Me::ERR_JSON);
    status = 403;
    CHECK(sdk.get_depot_simulation_routes("d") == CRoute4Me::ERR_HTTP);
    status = 200;
    response = "[]";
    return sdk.view_depot_simulation_job("j") == 0 && captured.url == api + "job/view/j" && detached();
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("test&key");
        passed = check(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
