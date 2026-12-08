#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "Route query check failed at line " << __LINE__ << '\n'; return false; } } while (false)
const char* urls[] = {
    "https://wh.route4me.com/modules/api/v5.1/routes?api_key=key%26value",
    "https://wh.route4me.com/modules/api/v5.0/routes/lookup-for-new-destination?api_key=key%26value"
};
const char* replies[] = {
    R"({"data":[{"route_id":"same","custom_data":[{"x":null}]},{"route_id":"same"}],"links":{"next":"opaque"},"meta":{"total":5000000000},"route_ids":["same","same"],"extra":null})",
    R"([{"route_id":"same","recommended_insertion_stop_number":2,"time":{"old":12,"new":15},"extra":null},{"route_id":"same","opaque":[null,false]}])"
};

int call(CRoute4Me& sdk, bool lookup, const Json::Value& body)
{
    return lookup ? sdk.lookup_routes_for_new_destination_v5(body) : sdk.get_routes_by_filter_v51(body);
}

bool matches(bool lookup, const Json::Value& body)
{
    CHECK(captured.method == "POST" && captured.url == urls[lookup]);
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value parsed;
    std::string errors;
    std::istringstream input(captured.payload);
    return Json::parseFromStream(reader, input, &parsed, &errors) && parsed == body;
}

bool requests(CRoute4Me& sdk, const Json::Value (&bodies)[2])
{
    for (bool lookup : {false, true}) {
        const Json::Value original(bodies[lookup]);
        response = replies[lookup];
        const auto before = transfers;
        CHECK(call(sdk, lookup, bodies[lookup]) == 0 && transfers == before + 1);
        CHECK(matches(lookup, bodies[lookup]) && bodies[lookup] == original);
        CHECK(sdk.get_raw_resp() == response);
        if (lookup) CHECK(sdk.get_json_resp().size() == 2 && sdk.get_json_resp()[1]["opaque"].size() == 2);
        else CHECK(sdk.get_json_resp()["meta"]["total"].asInt64() == 5000000000LL && sdk.get_json_resp()["route_ids"].size() == 2);
        response = lookup ? "[]" : "{\"data\":[]}";
        CHECK(call(sdk, lookup, Json::Value(Json::objectValue)) == 0 && matches(lookup, Json::Value(Json::objectValue)));
    }
    // Explicit route IDs are a supported alternative to a scheduled date.
    Json::Value ids(bodies[1]); ids.removeMember("scheduled_for");
    ids["route_ids"].append("r /&+"); ids["route_ids"].append("r /&+");
    response = "[]";
    CHECK(sdk.lookup_routes_for_new_destination_v5(ids) == 0 && matches(true, ids));
    // A caller may pass the previous parsed reply (or a nested object) directly.
    response = R"({"data":[],"next_request":{"filters":{"route_id":"next"}}})";
    CHECK(sdk.get_routes_by_filter_v51(bodies[0]) == 0);
    const Json::Value next(sdk.get_json_resp()["next_request"]);
    response = R"({"data":[]})";
    CHECK(sdk.get_routes_by_filter_v51(sdk.get_json_resp()["next_request"]) == 0 && matches(false, next));
    const Json::Value previous(sdk.get_json_resp());
    response = "[]";
    return sdk.lookup_routes_for_new_destination_v5(sdk.get_json_resp()) == 0 && matches(true, previous);
}

bool validation(CRoute4Me& sdk, const Json::Value (&bodies)[2])
{
    const auto before = transfers;
    CRoute4Me emptyKey(""), badKey("escape-failure");
    for (bool lookup : {false, true}) {
        for (const auto& bad : {Json::Value(), Json::Value(true), Json::Value(1), Json::Value(1.0), Json::Value("text"), Json::Value(Json::arrayValue)}) {
            CHECK(call(sdk, lookup, bad) == CRoute4Me::ERR_PARAM_TP);
            CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
        }
        CHECK(call(emptyKey, lookup, bodies[lookup]) == CRoute4Me::ERR_PARAM);
        CHECK(call(badKey, lookup, bodies[lookup]) == CRoute4Me::ERR_CURL);
    }
    return transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk, const Json::Value (&bodies)[2])
{
    for (bool lookup : {false, true}) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{403, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"x\":1,\"x\":2}", CRoute4Me::ERR_JSON}, Failure{200, "true", CRoute4Me::ERR_JSON},
                Failure{200, "null", CRoute4Me::ERR_JSON}, Failure{200, "{}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"],\"detail\":\"retained\"}", CRoute4Me::ERR_API}}) {
            status = 200; response = replies[lookup]; CHECK(call(sdk, lookup, bodies[lookup]) == 0);
            status = failure.http; response = failure.body;
            CHECK(call(sdk, lookup, bodies[lookup]) == failure.error && sdk.get_err_code() == failure.error && detached());
            CHECK(sdk.get_raw_resp() == response);
        }
        CHECK(sdk.get_json_resp()["detail"] == "retained");
        status = 200; response = replies[!lookup];
        CHECK(call(sdk, lookup, bodies[lookup]) == CRoute4Me::ERR_JSON);
        response = replies[lookup]; transferResult = CURLE_RECV_ERROR;
        CHECK(call(sdk, lookup, bodies[lookup]) == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK; failInfo = true;
        CHECK(call(sdk, lookup, bodies[lookup]) == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false; failSetopt = true; const auto before = transfers;
        CHECK(call(sdk, lookup, bodies[lookup]) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call(sdk, lookup, bodies[lookup]) == 0 && matches(lookup, bodies[lookup]));
    }
    for (const char* bad : {"{\"data\":null}", "{\"data\":{}}", "{\"data\":1}"}) {
        response = bad; CHECK(sdk.get_routes_by_filter_v51(bodies[0]) == CRoute4Me::ERR_JSON);
        CHECK(sdk.get_raw_resp() == response);
    }
    Json::Value ids(Json::arrayValue); ids.append(1);
    status = 202; response.clear(); responseHeaders = "HTTP/1.1 202 Accepted\r\nx-job-id: prior\r\nLocation: /prior\r\n\r\n";
    CHECK(sdk.remove_address_book_contacts_by_ids_v5(ids) == 0 && usedHeaderCallback && detached());
    status = 200; response = replies[0];
    CHECK(call(sdk, false, bodies[0]) == 0 && matches(false, bodies[0]) && !sdk.get_json_resp().isMember("jobId"));
    response = "{\"errors\":\"a custom value\"}";
    CHECK(sdk.get_route_custom_data_v5("route") == 0);
    CHECK(call(sdk, true, bodies[1]) == CRoute4Me::ERR_API);
    status = 204; response.clear(); CHECK(sdk.delete_customer_v5("customer") == 0);
    CHECK(call(sdk, false, bodies[0]) == CRoute4Me::ERR_CURL_EMPTY);
    status = 200; response = "null"; CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
    CHECK(call(sdk, true, bodies[1]) == CRoute4Me::ERR_JSON);
    response = "{}"; CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    response = replies[1];
    return call(sdk, true, bodies[1]) == 0 && matches(true, bodies[1]);
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        Json::Value bodies[2] = {Json::Value(Json::objectValue), Json::Value(Json::objectValue)};
        bodies[0]["filters"]["schedule_date"].append("2030-01-01");
        bodies[0]["filters"]["schedule_date"].append("2030-01-31");
        bodies[0]["filters"]["member_id"] = Json::Int64(5000000000LL);
        bodies[0]["timezone"] = "UTC"; bodies[0]["page"] = 1; bodies[0]["per_page"] = 30;
        Json::Value order(Json::arrayValue); order.append("route_created_unix"); order.append("desc");
        bodies[0]["order_by"].append(order); bodies[0]["order_by"].append(order);
        bodies[1]["lat"] = 39.96; bodies[1]["lng"] = -83.01;
        bodies[1]["scheduled_for"] = "2030-01-01"; bodies[1]["route_info_server"] = "v5";
        bodies[1]["insert_mode"] = "optimal_anywhere"; bodies[1]["recommend_by"] = "duration";
        bodies[1]["lookup_results_limit"] = 5;
        for (auto& body : bodies) {
            body["extensions"]["wide"] = std::numeric_limits<Json::UInt64>::max();
            body["extensions"]["text"] = std::string("caf\xc3\xa9\0body", 10);
            body["extensions"]["null"] = Json::Value();
        }
        passed = requests(sdk, bodies) && validation(sdk, bodies) && errorsAndReuse(sdk, bodies);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
