#include "SimulatedCurl.h"
#include <iostream>
#include <string>
#include <route4me.h>

namespace {
using namespace simulated_curl;
const std::string endpoint = "https://api.route4me.com/api/asset/find_route.php?api_key=key%26value&query=";
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Asset route check failed at line " << __LINE__ << '\n'; return false; } } while (false)

class Client : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    int lookupPreviousResponse() { return find_asset_route_raw(m_raw_resp); }
};

bool matches(const std::string& encodedQuery)
{
    CHECK(captured.method == "GET" && captured.url == endpoint + encodedQuery);
    CHECK(captured.headers.empty() && captured.payload.empty() && !usedVerbose);
    CHECK(!usedMime && !usedHeaderCallback && detached());
    return true;
}

bool requests(Client& sdk)
{
    const std::string query = std::string("A /+?&#%\0z", 10) + "\xc3\xa9";
    response = std::string("B\0\xff", 3);
    auto before = transfers;
    CHECK(sdk.find_asset_route_raw(query) == 0 && transfers == before + 1);
    CHECK(matches("A%20%2F%2B%3F%26%23%25%00z%C3%A9"));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp().isNull());

    status = 204;
    response.clear();
    before = transfers;
    CHECK(sdk.lookupPreviousResponse() == 0 && transfers == before + 1 && matches("B%00%FF"));
    CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    return true;
}

bool failuresAndReuse(Client& sdk)
{
    for (long http : {302L, 503L}) {
        status = http;
        response = R"({"errors":["response from service"]})";
        const auto before = transfers;
        CHECK(sdk.find_asset_route_raw("opaque") == CRoute4Me::ERR_HTTP && transfers == before + 1);
        CHECK(matches("opaque") && sdk.get_raw_resp() == response && sdk.get_json_resp().isNull());
    }
    CRoute4Me noKey("");
    const auto before = transfers;
    CHECK(noKey.find_asset_route_raw("id") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.find_asset_route_raw("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    CHECK(sdk.find_asset_route_raw("escape-failure") == CRoute4Me::ERR_CURL && transfers == before);
    transferResult = CURLE_RECV_ERROR;
    CHECK(sdk.find_asset_route_raw("again") == CRoute4Me::ERR_CURL_RESP && transfers == before + 1);
    transferResult = CURLE_OK;

    status = 200;
    response = R"({"tracking":"legacy"})";
    CHECK(sdk.asset_tracking("ABC/1") == 0 && sdk.get_json_resp()["tracking"] == "legacy");
    CHECK(captured.url == "https://route4me.com/api.v4/status.php?api_key=key%26value&tracking=ABC%2F1");
    CHECK(sdk.find_asset_route_raw("001") == 0 && matches("001"));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp().isNull());
    return true;
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        Client sdk("key&value", true);
        passed = requests(sdk) && failuresAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
