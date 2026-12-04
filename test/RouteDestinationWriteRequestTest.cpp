#include "SimulatedCurl.h"

#include <functional>
#include <iostream>
#include <limits>
#include <sstream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "Destination write check failed at line " << __LINE__ << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/route-destinations";

bool matches(const char* method, const std::string& path, const Json::Value& body = Json::Value())
{
    if (captured.method != method || captured.url != base + path + "?api_key=key%26value" ||
        captured.headers != std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} ||
        usedMime || usedHeaderCallback || !detached()) return false;
    if (body.isNull()) return captured.payload.empty();
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value parsed;
    std::string errors;
    std::istringstream input(captured.payload);
    return Json::parseFromStream(reader, input, &parsed, &errors) && parsed == body;
}

bool requests(CRoute4Me& sdk, const Json::Value& data)
{
    const Json::Value original(data);
    response = R"({"route_destination_id":18446744073709551615,"route_id":"route","is_visited":true,"json_custom_data":{"nested":[null,"same","same"]}})";
    CHECK(sdk.update_route_destination_v5(data) == 0 && matches("PUT", "", data));
    CHECK(data == original && sdk.get_raw_resp() == response);
    CHECK(sdk.get_json_resp()["route_destination_id"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
    for (const auto& id : {std::pair{"18446744073709551615", "18446744073709551615"},
            std::pair{"a /&+?#%", "a%20%2F%26%2B%3F%23%25"}, std::pair{"caf\xc3\xa9", "caf%C3%A9"},
            std::pair{".", "%2E"}, std::pair{"..", "%2E%2E"}}) {
        CHECK(sdk.delete_route_destination_v5(id.first) == 0 && matches("DELETE", "/" + std::string(id.second)));
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["json_custom_data"]["nested"].size() == 3);
    }
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (const auto& value : {Json::Value(), Json::Value(1), Json::Value("text"), Json::Value(Json::arrayValue)})
        CHECK(sdk.update_route_destination_v5(value) == CRoute4Me::ERR_PARAM_TP);
    CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    CHECK(sdk.delete_route_destination_v5(nullptr) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.delete_route_destination_v5("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.delete_route_destination_v5("escape-failure") == CRoute4Me::ERR_CURL);
    CRoute4Me noKey(""), badKey("escape-failure");
    CHECK(noKey.update_route_destination_v5(Json::Value(Json::objectValue)) == CRoute4Me::ERR_PARAM);
    CHECK(noKey.delete_route_destination_v5("id") == CRoute4Me::ERR_PARAM);
    CHECK(badKey.delete_route_destination_v5("id") == CRoute4Me::ERR_CURL);
    return transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk, const Json::Value& data)
{
    const std::function<int()> calls[] = {
        [&] { return sdk.update_route_destination_v5(data); },
        [&] { return sdk.delete_route_destination_v5("id"); }
    };
    struct Failure { long http; const char* body; int error; };
    for (const auto& call : calls) {
        for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{403, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"id\":1,\"id\":2}", CRoute4Me::ERR_JSON}, Failure{200, "[]", CRoute4Me::ERR_JSON},
                Failure{200, "true", CRoute4Me::ERR_JSON}, Failure{200, "null", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"],\"detail\":\"retained\"}", CRoute4Me::ERR_API}}) {
            status = 200; response = R"({"stale":true})";
            CHECK(call() == 0);
            status = failure.http; response = failure.body;
            CHECK(call() == failure.error && sdk.get_err_code() == failure.error && detached());
            CHECK(sdk.get_raw_resp() == response && (!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("stale")));
        }
        CHECK(sdk.get_json_resp()["detail"] == "retained");
        status = 200; response = "{}";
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
        CHECK(call() == 0 && detached());
    }
    Json::Value ids(Json::arrayValue); ids.append("vehicle");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: previous\r\nLocation: previous\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback && detached());
    status = 200; response = "{}";
    CHECK(calls[0]() == 0 && matches("PUT", "", data));
    status = 204; response.clear();
    CHECK(sdk.delete_customer_v5("customer") == 0);
    CHECK(calls[1]() == CRoute4Me::ERR_CURL_EMPTY);
    status = 200; response = "null";
    CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
    CHECK(calls[0]() == CRoute4Me::ERR_JSON);
    response = R"({"legacy":true})";
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    return calls[1]() == 0 && matches("DELETE", "/id");
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        Json::Value data;
        data["route_id"] = "route";
        data["route_destination_id"] = std::numeric_limits<Json::UInt64>::max();
        data["is_visited"] = true;
        data["lat"] = 38.135238;
        data["lng"] = -85.692270;
        data["extensions"]["nullable"] = Json::Value();
        data["extensions"]["text"] = std::string("caf\xc3\xa9\0note", 10);
        data["extensions"]["values"].append("same");
        data["extensions"]["values"].append("same");
        passed = requests(sdk, data) && validation(sdk) && errorsAndReuse(sdk, data);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
