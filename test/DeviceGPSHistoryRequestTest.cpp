#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "Device GPS check failed at line " << __LINE__ << '\n'; return false; } } while (false)
const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/gps";

bool matches(const std::string& encoded = "vehicle")
{
    return captured.method == "GET" && captured.payload.empty() &&
        captured.url == endpoint + "?api_key=key%26value&format=json&vehicle_id=" + encoded &&
        captured.headers == std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} &&
        !usedMime && !usedHeaderCallback && detached();
}

bool requests(CRoute4Me& sdk)
{
    // Synthetic JSON values exercise forwarding, not a claimed provider envelope.
    response = R"({"unknown":{"wide":18446744073709551615,"lat":-33.25,"nullable":null,"tags":["same","same"]},"status":false})";
    for (const auto& id : {std::pair{"vehicle", "vehicle"}, std::pair{"0005000000000", "0005000000000"},
            std::pair{"a /&+?#%", "a%20%2F%26%2B%3F%23%25"}, std::pair{"caf\xc3\xa9", "caf%C3%A9"}}) {
        const std::string vehicle = id.first, original = vehicle;
        const auto before = transfers;
        CHECK(sdk.get_device_tracking_history_v5(vehicle) == 0 && transfers == before + 1 && matches(id.second));
        CHECK(vehicle == original && sdk.get_raw_resp() == response);
        const auto& reply = sdk.get_json_resp();
        CHECK(reply["unknown"]["wide"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
        CHECK(reply["unknown"]["lat"].asDouble() == -33.25 && reply["unknown"].isMember("nullable") && reply["status"] == false);
    }
    CHECK(sdk.get_device_tracking_history_v5(std::string("x\0y", 3)) == 0 && matches("x%00y"));
    struct Value { const char* text; Json::Value expected; };
    for (const auto& value : {Value{"[]", Json::Value(Json::arrayValue)}, Value{"{}", Json::Value(Json::objectValue)},
            Value{"true", Json::Value(true)}, Value{"false", Json::Value(false)}, Value{"null", Json::Value()},
            Value{"0", Json::Value(0)}, Value{"-5", Json::Value(-5)}, Value{"1.25", Json::Value(1.25)},
            Value{"18446744073709551615", Json::Value(std::numeric_limits<Json::UInt64>::max())},
            Value{"\"opaque + & value\"", Json::Value("opaque + & value")}}) {
        response = value.text;
        CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0 && matches());
        CHECK(sdk.get_json_resp() == value.expected && sdk.get_raw_resp() == response);
    }
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    CHECK(sdk.get_device_tracking_history_v5("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    CHECK(sdk.get_device_tracking_history_v5("escape-failure") == CRoute4Me::ERR_CURL);
    CRoute4Me noKey(""), badKey("escape-failure");
    CHECK(noKey.get_device_tracking_history_v5("vehicle") == CRoute4Me::ERR_PARAM);
    CHECK(badKey.get_device_tracking_history_v5("vehicle") == CRoute4Me::ERR_CURL);
    return transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    auto call = [&] { return sdk.get_device_tracking_history_v5("vehicle"); };
    struct Failure { long http; const char* body; int error; };
    for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{404, "{}", CRoute4Me::ERR_HTTP},
            Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
            Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
            Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "null trailing", CRoute4Me::ERR_JSON},
            Failure{200, "true false", CRoute4Me::ERR_JSON}, Failure{200, "{\"value\":1,\"value\":2}", CRoute4Me::ERR_JSON},
            Failure{200, "[1,]", CRoute4Me::ERR_JSON}, Failure{200, "/*comment*/ null", CRoute4Me::ERR_JSON},
            Failure{200, "{\"errors\":[\"denied\"],\"detail\":\"retained\"}", CRoute4Me::ERR_API}}) {
        status = 200; response = R"({"stale":true})";
        CHECK(call() == 0);
        status = failure.http; response = failure.body;
        const auto before = transfers;
        CHECK(call() == failure.error && sdk.get_err_code() == failure.error && transfers == before + 1 && detached());
        CHECK(sdk.get_raw_resp() == response && (!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("stale")));
    }
    CHECK(sdk.get_json_resp()["detail"] == "retained");
    status = 200; response = "null";
    transferResult = CURLE_RECV_ERROR;
    CHECK(call() == CRoute4Me::ERR_CURL_RESP && detached());
    transferResult = CURLE_OK;
    failInfo = true;
    CHECK(call() == CRoute4Me::ERR_CURL_RESP && detached());
    failInfo = false;
    failSetopt = true;
    const auto before = transfers;
    CHECK(call() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
    failSetopt = false;
    CHECK(call() == 0 && matches() && sdk.get_json_resp().isNull());

    // Existing parser modes retain their own contracts on the same handle.
    response = "false";
    CHECK(sdk.get_user_locations() == CRoute4Me::ERR_JSON);
    CHECK(call() == 0 && sdk.get_json_resp() == false && matches());
    response = "0";
    CHECK(sdk.mark_address_visited_get("route", "address", true) == 0 && sdk.get_json_resp() == 0);
    response = "1.25";
    CHECK(sdk.mark_address_visited_get("route", "address", true) == CRoute4Me::ERR_JSON);
    CHECK(call() == 0 && sdk.get_json_resp() == 1.25);
    status = 204; response.clear();
    CHECK(sdk.delete_customer_v5("customer") == 0 && sdk.get_json_resp().isNull());
    CHECK(call() == CRoute4Me::ERR_CURL_EMPTY);
    status = 200;
    CHECK(sdk.export_tracking_history_v5(Json::Value(Json::objectValue)) == 0 && sdk.get_raw_resp().empty());
    CHECK(captured.url == "https://wh.route4me.com/modules/api/v5.0/tracking-history/export?api_key=key%26value");
    response = std::string("csv\0tail", 8);
    CHECK(sdk.export_tracking_history_v5(Json::Value(Json::objectValue)) == 0 && sdk.get_raw_resp() == response && sdk.get_json_resp().isNull());
    Json::Value vehicleIds(Json::arrayValue); vehicleIds.append("one");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: earlier\r\nLocation: earlier\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(vehicleIds) == 0 && usedHeaderCallback && detached());
    status = 200; response = "[]";
    CHECK(call() == 0 && matches() && sdk.get_json_resp().isArray());
    response = R"({"legacy":true})";
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/user.php?api_key=key%26value");
    response = "null";
    return call() == 0 && matches() && sdk.get_json_resp().isNull();
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk) && validation(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
