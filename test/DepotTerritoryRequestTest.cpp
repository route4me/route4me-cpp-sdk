#include "SimulatedCurl.h"
#include <iostream>
#include <limits>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)

bool matches(const std::string& page)
{
    CHECK(captured.method == "GET" && captured.payload.empty());
    CHECK(captured.url == "https://apps.route4me.com/depots/territory/api/v1.0/territory/?api_key=key%26value&page=" + page);
    CHECK(captured.headers.empty() && !usedMime && !usedHeaderCallback && detached());
    return true;
}

bool requests(CRoute4Me& sdk)
{
    // Synthetic bytes prove forwarding; they do not assert a provider format.
    for (const auto& bytes : {std::string(), std::string("plain\r\ntext"), std::string("binary\0tail", 11),
                             std::string("{\"unknown\":[1,null,false]}"), std::string("<opaque>data</opaque>")}) {
        response = bytes;
        const auto before = transfers;
        CHECK(sdk.get_depot_territory(1) == 0 && transfers == before + 1 && matches("1"));
        CHECK(sdk.get_raw_resp() == bytes && sdk.get_json_resp().isNull());
    }
    response = "opaque";
    CHECK(sdk.get_depot_territory(0) == 0 && matches("0"));
    CHECK(sdk.get_depot_territory(-1) == 0 && matches("-1"));
    CHECK(sdk.get_depot_territory(std::numeric_limits<Json::Int64>::min()) == 0 && matches("-9223372036854775808"));
    CHECK(sdk.get_depot_territory(5000000000LL) == 0 && matches("5000000000"));
    CHECK(sdk.get_depot_territory(std::numeric_limits<Json::Int64>::max()) == 0 && matches("9223372036854775807"));
    return true;
}

bool validation()
{
    const auto before = transfers;
    CRoute4Me emptyKey(""), badKey("escape-failure");
    for (Json::Int64 page : {Json::Int64(0), Json::Int64(-1), std::numeric_limits<Json::Int64>::min()}) {
        CHECK(emptyKey.get_depot_territory(page) == CRoute4Me::ERR_PARAM);
        CHECK(emptyKey.get_json_resp().isNull() && emptyKey.get_raw_resp().empty());
    }
    CHECK(emptyKey.get_depot_territory(1) == CRoute4Me::ERR_PARAM);
    CHECK(badKey.get_depot_territory(1) == CRoute4Me::ERR_CURL);
    return transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (long http : {301L, 302L, 303L, 401L, 404L, 500L}) {
        status = http; response = "opaque failure";
        const auto before = transfers;
        CHECK(sdk.get_depot_territory(1) == CRoute4Me::ERR_HTTP && transfers == before + 1);
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp().isNull() && detached());
    }
    status = 200; response = "recovered"; transferResult = CURLE_RECV_ERROR;
    CHECK(sdk.get_depot_territory(1) == CRoute4Me::ERR_CURL_RESP && detached());
    transferResult = CURLE_OK; failInfo = true;
    CHECK(sdk.get_depot_territory(1) == CRoute4Me::ERR_CURL_RESP && detached());
    failInfo = false; failSetopt = true;
    const auto before = transfers;
    CHECK(sdk.get_depot_territory(1) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
    failSetopt = false;
    CHECK(sdk.get_depot_territory(1) == 0 && matches("1"));
    for (const char* scalar : {"true", "7", "\"opaque\""}) {
        response = scalar; CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
        CHECK(sdk.get_depot_territory(2) == 0 && sdk.get_raw_resp() == scalar && sdk.get_json_resp().isNull());
        response = scalar; CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
        CHECK(sdk.get_depot_territory(0) == 0 && matches("0") && sdk.get_json_resp().isNull());
    }
    Json::Value ids(Json::arrayValue); ids.append("vehicle");
    status = 202; response.clear(); responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = "raw";
    CHECK(sdk.get_depot_territory(3) == 0 && matches("3") && sdk.get_json_resp().isNull());
    status = 204; response.clear(); CHECK(sdk.delete_customer_v5("id") == 0);
    status = 200;
    CHECK(sdk.get_depot_territory(1) == 0 && sdk.get_raw_resp().empty() && matches("1"));
    CHECK(sdk.get_locations_list_v5(Json::Value(Json::objectValue)) == CRoute4Me::ERR_CURL_EMPTY);
    response = "{\"items\":[]}";
    CHECK(sdk.get_locations_list_v5(Json::Value(Json::objectValue)) == 0 && !captured.headers.empty());
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && detached());
    status = 200; response = "last"; responseHeaders.clear();
    return sdk.get_depot_territory(1) == 0 && matches("1") && sdk.get_json_resp().isNull();
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk) && validation() && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
