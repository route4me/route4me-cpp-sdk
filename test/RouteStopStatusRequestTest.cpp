#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "Stop status check failed at line " << __LINE__ << '\n'; return false; } } while (false)
const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/route-stop-status";

Json::Value destinationIds()
{
    Json::Value ids(Json::arrayValue);
    ids.append(785757406);
    ids.append(Json::Int64(5000000000LL));
    ids.append(785757406);
    ids.append(std::numeric_limits<Json::UInt64>::max());
    return ids;
}

bool matches(const Json::Value& ids, const char* statusValue)
{
    CHECK(captured.method == "POST" && captured.url == endpoint + "?api_key=key%26value");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedMime && !usedHeaderCallback && detached());
    Json::Value expected(Json::objectValue), actual;
    expected["destination_ids"] = ids;
    expected["status"] = statusValue;
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::istringstream input(captured.payload);
    std::string errors;
    return Json::parseFromStream(reader, input, &actual, &errors) && actual == expected;
}

bool requests(CRoute4Me& sdk)
{
    const auto ids = destinationIds(), original = ids;
    response = R"({"status":true,"status_code":200,"is_success_status_code":true,"extension":{"wide":18446744073709551615,"nullable":null,"nested":["same","same"]}})";
    for (const char* value : {"Skipped", "Completed", "Failed", "Empty"}) {
        const auto before = transfers;
        CHECK(sdk.update_route_stop_status(ids, value) == 0 && transfers == before + 1 && ids == original);
        CHECK(matches(ids, value) && sdk.get_raw_resp() == response);
        const auto& reply = sdk.get_json_resp();
        CHECK(reply["status"].asBool() && reply["status_code"] == 200 && reply["extension"].isMember("nullable"));
        CHECK(reply["extension"]["wide"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
    }
    Json::Value one(Json::arrayValue); one.append(1);
    return sdk.update_route_stop_status(one, "Empty") == 0 && matches(one, "Empty");
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    const auto ids = destinationIds();
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("1"),
                           Json::Value(Json::objectValue), Json::Value(Json::arrayValue)})
        CHECK(sdk.update_route_stop_status(bad, "Completed") == CRoute4Me::ERR_PARAM_TP);
    for (const auto& bad : {Json::Value(), Json::Value(true), Json::Value("1"), Json::Value(1.0),
                           Json::Value(1.25), Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
        auto mixed = ids;
        mixed.append(bad);
        CHECK(sdk.update_route_stop_status(mixed, "Completed") == CRoute4Me::ERR_PARAM_TP);
    }
    for (const char* bad : {static_cast<const char*>(nullptr), "", "completed", "planned", "Unknown", "Completed "})
        CHECK(sdk.update_route_stop_status(ids, bad) == CRoute4Me::ERR_PARAM);
    CRoute4Me noKey(""), badKey("escape-failure");
    CHECK(noKey.update_route_stop_status(ids, "Completed") == CRoute4Me::ERR_PARAM);
    CHECK(badKey.update_route_stop_status(ids, "Completed") == CRoute4Me::ERR_CURL);
    CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty() && !sdk.get_err_msg().empty());
    return transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    const auto ids = destinationIds();
    auto call = [&] { return sdk.update_route_stop_status(ids, "Completed"); };
    struct Failure { long http; const char* body; int error; };
    for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{400, "{}", CRoute4Me::ERR_HTTP},
            Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
            Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
            Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
            Failure{200, "{\"status\":true,\"status\":false}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API},
            Failure{200, "[]", CRoute4Me::ERR_JSON}, Failure{200, "{}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"status\":1}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"status\":null}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"status\":\"Completed\"}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"status\":false,\"detail\":\"not updated\"}", CRoute4Me::ERR_API}}) {
        status = 200; response = R"({"status":true,"stale":true})";
        CHECK(call() == 0);
        status = failure.http; response = failure.body;
        const auto before = transfers;
        CHECK(call() == failure.error && sdk.get_err_code() == failure.error && transfers == before + 1 && detached());
        CHECK(sdk.get_raw_resp() == response && (!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("stale")));
    }
    CHECK(sdk.get_json_resp()["status"] == false && sdk.get_json_resp()["detail"] == "not updated");
    status = 200; response = R"({"status":true})";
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
    CHECK(call() == 0 && matches(ids, "Completed"));

    Json::Value vehicleIds(Json::arrayValue); vehicleIds.append("one");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: earlier\r\nLocation: /jobs/earlier\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(vehicleIds) == 0 && usedHeaderCallback && detached());
    status = 200; response = R"({"status":true})";
    CHECK(call() == 0 && matches(ids, "Completed") && !sdk.get_json_resp().isMember("jobId"));
    Json::Value wholeRoute(Json::objectValue); wholeRoute["status"] = "paused";
    response = R"({"route_id":"route/A","status":"paused"})";
    CHECK(sdk.update_route_status("route/A", wholeRoute) == 0 && captured.method == "POST");
    CHECK(captured.url == "https://wh.route4me.com/modules/api/v5.0/route-status/route%2FA?api_key=key%26value");
    CHECK(sdk.get_json_resp()["status"] == "paused" && detached());
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/user.php?api_key=key%26value");
    response = R"({"status":true})";
    return call() == 0 && matches(ids, "Completed");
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
