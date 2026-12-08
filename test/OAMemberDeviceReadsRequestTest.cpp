#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "OA device read check failed at line " << __LINE__ << ": " << #expr << '\n'; return false; } } while (false)
class DeviceClient : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    const std::string& raw_response_ref() const { return m_raw_resp; }
};

const char* listReply = R"({"data":[{"device_id":"same","extension":[null,false]},{"device_id":"same","extension":[null,false]}],"metadata":{"wide":18446744073709551615},"extra":null})";
// Synthetic records verify forwarding, not a fixed track-record schema.
const char* trackReply = R"([{"point":[-33.25,151.5],"timestamp":5000000000,"extension":[null,false]},{"point":[-33.25,151.5],"timestamp":5000000000,"extension":[null,false]}])";

int call(CRoute4Me& sdk, unsigned operation)
{
    if (operation == 0) return sdk.get_oa_user_member_devices();
    if (operation == 1) return sdk.get_oa_member_devices(7);
    return sdk.get_oa_member_device_track("id");
}

int list(CRoute4Me& sdk, unsigned operation, const Json::Value& filters)
{
    return operation == 0 ? sdk.get_oa_user_member_devices(filters) : sdk.get_oa_member_devices(7, filters);
}

bool matchesGet(const std::string& path, const std::string& query = "")
{
    CHECK(captured.method == "GET" && captured.payload.empty());
    CHECK(captured.url == "https://oa.route4me.com/api/v1/user/" + path + "?api_key=key%26value" + query);
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    return !usedVerbose && !usedHeaderCallback && !usedMime && detached();
}

bool matches(unsigned operation, const std::string& query = "", const std::string& encoded = "")
{
    const std::string id = encoded.empty() ? (operation == 1 ? "7" : "id") : encoded;
    const std::string path = operation == 0 ? "members/devices" : operation == 1 ?
        "members/" + id + "/devices" : "members/devices/" + id + "/track";
    return matchesGet(path, query);
}

bool requests(DeviceClient& sdk)
{
    for (unsigned operation = 0; operation != 3; ++operation) {
        response = operation == 2 ? trackReply : listReply;
        const auto before = transfers;
        CHECK(call(sdk, operation) == 0 && transfers == before + 1 && matches(operation));
        CHECK(sdk.get_raw_resp() == response);
        const auto& reply = sdk.get_json_resp();
        if (operation == 2) {
            CHECK(reply.size() == 2 && reply[0] == reply[1]);
            CHECK(reply[0]["point"][0].asDouble() == -33.25 && reply[0]["timestamp"].asInt64() == 5000000000LL);
        } else {
            CHECK(reply["data"].size() == 2 && reply["data"][0] == reply["data"][1]);
            CHECK(reply["metadata"]["wide"].asUInt64() == std::numeric_limits<Json::UInt64>::max() && reply.isMember("extra"));
        }
        response = operation == 2 ? "[]" : "{\"data\":[]}";
        CHECK(call(sdk, operation) == 0 && matches(operation));
    }
    response = listReply;
    for (Json::Int64 id : {std::numeric_limits<Json::Int64>::min(), Json::Int64(-1), Json::Int64(0),
            std::numeric_limits<Json::Int64>::max()})
        CHECK(sdk.get_oa_member_devices(id) == 0 && matches(1, "", std::to_string(id)));
    response = trackReply;
    for (const auto& id : {std::pair{"0005000000000", "0005000000000"}, std::pair{"a /&+?#%", "a%20%2F%26%2B%3F%23%25"},
            std::pair{".", "%2E"}, std::pair{"..", "%2E%2E"}, std::pair{"caf\xc3\xa9", "caf%C3%A9"}})
        CHECK(sdk.get_oa_member_device_track(id.first) == 0 && matches(2, "", id.second));
    CHECK(sdk.get_oa_member_device_track(std::string("x\0y", 3)) == 0 && matches(2, "", "x%00y"));
    response = "prior /&+";
    CHECK(sdk.export_tracking_history_v5(Json::Value(Json::objectValue)) == 0);
    const std::string& prior = sdk.raw_response_ref();
    CHECK(prior == "prior /&+");
    response = trackReply;
    return sdk.get_oa_member_device_track(prior) == 0 && matches(2, "", "prior%20%2F%26%2B");
}

bool filtersAndAliases(CRoute4Me& sdk)
{
    for (unsigned operation : {0U, 1U}) {
        Json::Value filters(Json::objectValue);
        filters["created_time_from_ts"] = std::numeric_limits<Json::Int64>::min();
        filters["created_time_trim_ts"] = std::numeric_limits<Json::UInt64>::max();
        filters["last_moved_at_from_ts"] = -1;
        filters["last_moved_at_trim_ts"] = 0;
        filters["last_position_received_from_ts"] = Json::Int64(5000000000LL);
        filters["last_position_received_trim_ts"] = -2;
        filters["limit"] = 0;
        filters["offset"] = -5;
        filters["search"] = "a /&+?#% caf\xc3\xa9";
        if (operation == 0) filters["member_id"] = std::numeric_limits<Json::UInt64>::max();
        const Json::Value original(filters);
        const std::string expected = "&created_time_from_ts=-9223372036854775808&created_time_trim_ts=18446744073709551615"
            "&last_moved_at_from_ts=-1&last_moved_at_trim_ts=0&last_position_received_from_ts=5000000000"
            "&last_position_received_trim_ts=-2&limit=0" +
            std::string(operation == 0 ? "&member_id=18446744073709551615" : "") +
            "&offset=-5&search=a%20%2F%26%2B%3F%23%25%20caf%C3%A9";
        response = listReply;
        CHECK(list(sdk, operation, filters) == 0 && matches(operation, expected) && filters == original);

        filters = Json::Value(Json::objectValue); filters["search"] = "";
        CHECK(list(sdk, operation, filters) == 0 && matches(operation) && filters["search"] == "" && filters.size() == 1);
        filters["offset"] = 0;
        CHECK(list(sdk, operation, filters) == 0 && matches(operation, "&offset=0") && filters["offset"].isInt());
        for (const char* reply : {"{\"data\":[],\"metadata\":null}", "{\"data\":[],\"metadata\":[1]}", "{\"data\":[],\"metadata\":\"opaque\"}"}) {
            response = reply;
            CHECK(call(sdk, operation) == 0 && sdk.get_raw_resp() == reply && sdk.get_json_resp().isMember("metadata"));
        }

        // Filters may alias either the previous parsed response or a nested value.
        response = "{\"search\":\"alias /&+\",\"offset\":-2}";
        CHECK(sdk.get_subusers() == 0);
        response = listReply;
        CHECK(list(sdk, operation, sdk.get_json_resp()) == 0 && matches(operation, "&offset=-2&search=alias%20%2F%26%2B"));
        response = "{\"filters\":{\"limit\":18446744073709551615}}";
        CHECK(sdk.get_subusers() == 0);
        response = listReply;
        CHECK(list(sdk, operation, sdk.get_json_resp()["filters"]) == 0 && matches(operation, "&limit=18446744073709551615"));
    }
    return true;
}

bool deviceLookup(DeviceClient& sdk)
{
    Json::Value filters(Json::objectValue);
    filters["offset"] = 0;
    filters["created_time_from_ts"] = std::numeric_limits<Json::Int64>::min();
    filters["created_time_trim_ts"] = std::numeric_limits<Json::UInt64>::max();
    filters["last_moved_at_from_ts"] = -2;
    filters["last_moved_at_trim_ts"] = 4;
    filters["last_position_received_from_ts"] = 1;
    filters["last_position_received_trim_ts"] = 3;
    const Json::Value original(filters);
    response = listReply;
    const auto before = transfers;
    CHECK(sdk.get_oa_member_device("device /+", filters) == 0 && transfers == before + 1 && filters == original);
    CHECK(matchesGet("members/devices/device%20%2F%2B", "&created_time_from_ts=-9223372036854775808&created_time_trim_ts=18446744073709551615"
        "&last_moved_at_from_ts=-2&last_moved_at_trim_ts=4&last_position_received_from_ts=1&last_position_received_trim_ts=3&offset=0"));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["data"].size() == 2 && sdk.get_json_resp().isMember("metadata"));
    // Both the ID and nested filters can refer to the SDK's previous response.
    response = R"({"f":{"offset":-1}})";
    CHECK(sdk.get_subusers() == 0);
    response = R"({"data":[]})";
    CHECK(sdk.get_oa_member_device(sdk.raw_response_ref(), sdk.get_json_resp()["f"]) == 0);
    CHECK(matchesGet("members/devices/%7B%22f%22%3A%7B%22offset%22%3A-1%7D%7D", "&offset=-1"));
    const auto previous = transfers;
    for (const char* key : {"limit", "search", "member_id", "unknown", "api_key"}) {
        Json::Value invalid(Json::objectValue);
        invalid[key] = 1;
        CHECK(sdk.get_oa_member_device("id", invalid) == CRoute4Me::ERR_PARAM);
    }
    filters["offset"] = 1.0;
    CHECK(sdk.get_oa_member_device("id", filters) == CRoute4Me::ERR_PARAM_TP);
    CHECK(sdk.get_oa_member_device("") == CRoute4Me::ERR_PARAM && transfers == previous);
    CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    response = R"({"data":{}})";
    CHECK(sdk.get_oa_member_device("id") == CRoute4Me::ERR_JSON);
    response = R"({"data":[]})";
    return sdk.get_oa_member_device("..") == 0 && matchesGet("members/devices/%2E%2E");
}

bool stopLookup(DeviceClient& sdk)
{
    const std::string success = R"({"data":{"stop_timestamp":"0000123","extension":null},"metadata":{"extra":true}})";
    response = success;
    auto before = transfers;
    CHECK(sdk.get_oa_member_device_stop("id/1", "0000123+04:00") == 0 && transfers == before + 1);
    CHECK(matchesGet("members/devices/id%2F1/stops/0000123%2B04%3A00") && sdk.get_raw_resp() == success);
    CHECK(sdk.get_json_resp()["data"].isMember("extension") && sdk.get_json_resp()["metadata"]["extra"] == true);
    response = "..";
    CHECK(sdk.export_tracking_history_v5(Json::Value(Json::objectValue)) == 0);
    response = success;
    CHECK(sdk.get_oa_member_device_stop(sdk.raw_response_ref(), sdk.raw_response_ref()) == 0);
    CHECK(matchesGet("members/devices/%2E%2E/stops/%2E%2E"));
    before = transfers;
    CHECK(sdk.get_oa_member_device_stop("", "timestamp") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_oa_member_device_stop("id", "") == CRoute4Me::ERR_PARAM && transfers == before);
    CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    response = R"({"error":"unavailable","code":"missing","details":{"field":"stop_timestamp"}})";
    CHECK(sdk.get_oa_member_device_stop("id", "timestamp") == CRoute4Me::ERR_API);
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["details"]["field"] == "stop_timestamp");
    status = 403; before = transfers;
    CHECK(sdk.get_oa_member_device_stop("id", "timestamp") == CRoute4Me::ERR_HTTP && transfers == before + 1);
    CHECK(sdk.get_raw_resp() == response && matchesGet("members/devices/id/stops/timestamp"));
    status = 200; response = R"({"data":[]})";
    CHECK(sdk.get_oa_member_device_stop("id", "timestamp") == CRoute4Me::ERR_JSON);
    response = success;
    return sdk.get_oa_member_device_stop("id", "timestamp") == 0 && sdk.get_err_code() == 0 && matchesGet("members/devices/id/stops/timestamp");
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    CHECK(sdk.get_oa_member_device_track("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    CHECK(sdk.get_oa_member_device_track("escape-failure") == CRoute4Me::ERR_CURL);
    for (unsigned operation : {0U, 1U}) {
        for (const auto& invalid : {Json::Value(), Json::Value(true), Json::Value(1), Json::Value("filters"), Json::Value(Json::arrayValue)})
            CHECK(list(sdk, operation, invalid) == CRoute4Me::ERR_PARAM_TP);
        for (const char* name : {"offset", "limit", "created_time_from_ts", "created_time_trim_ts", "last_moved_at_from_ts",
                "last_moved_at_trim_ts", "last_position_received_from_ts", "last_position_received_trim_ts", "member_id"}) {
            if (operation == 1 && std::string(name) == "member_id") continue;
            for (const auto& invalid : {Json::Value(), Json::Value(true), Json::Value(1.0), Json::Value("1"),
                    Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
                Json::Value filters(Json::objectValue); filters[name] = invalid;
                CHECK(list(sdk, operation, filters) == CRoute4Me::ERR_PARAM_TP && filters[name] == invalid);
            }
        }
        for (const auto& invalid : {Json::Value(), Json::Value(true), Json::Value(1), Json::Value(1.0),
                Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
            Json::Value filters(Json::objectValue); filters["search"] = invalid;
            CHECK(list(sdk, operation, filters) == CRoute4Me::ERR_PARAM_TP);
        }
        for (const char* name : {"unknown", "api_key", "api_token"}) {
            Json::Value filters(Json::objectValue); filters[name] = "caller";
            CHECK(list(sdk, operation, filters) == CRoute4Me::ERR_PARAM && filters[name] == "caller");
        }
        Json::Value filters(Json::objectValue); filters["search"] = "escape-failure";
        CHECK(list(sdk, operation, filters) == CRoute4Me::ERR_CURL);
    }
    Json::Value wrongScope(Json::objectValue); wrongScope["member_id"] = 7;
    CHECK(sdk.get_oa_member_devices(7, wrongScope) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    CRoute4Me noKey(""), badKey("escape-failure");
    for (unsigned operation = 0; operation != 3; ++operation) {
        CHECK(call(noKey, operation) == CRoute4Me::ERR_PARAM);
        CHECK(call(badKey, operation) == CRoute4Me::ERR_CURL);
    }
    return transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (unsigned operation = 0; operation != 3; ++operation) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{302, "redirect", CRoute4Me::ERR_HTTP}, Failure{403, "denied", CRoute4Me::ERR_HTTP},
                Failure{503, "failure", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "[] trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"data\":[],\"data\":[]}", CRoute4Me::ERR_JSON}, Failure{200, "true", CRoute4Me::ERR_JSON},
                Failure{200, "{}", CRoute4Me::ERR_JSON}, Failure{200, "{\"data\":null}", CRoute4Me::ERR_JSON},
                Failure{200, operation == 2 ? "{\"data\":[]}" : "[]", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"],\"detail\":\"retained\"}", CRoute4Me::ERR_API}}) {
            status = 200; response = operation == 2 ? trackReply : listReply;
            CHECK(call(sdk, operation) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call(sdk, operation) == failure.error && sdk.get_err_code() == failure.error && transfers == before + 1);
            CHECK(sdk.get_raw_resp() == response && !usedVerbose && detached());
            CHECK(!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("metadata"));
        }
        CHECK(sdk.get_json_resp()["detail"] == "retained");
        status = 200; response = operation == 2 ? trackReply : listReply; transferResult = CURLE_RECV_ERROR;
        CHECK(call(sdk, operation) == CRoute4Me::ERR_CURL_RESP && !usedVerbose && detached());
        transferResult = CURLE_OK; failInfo = true;
        CHECK(call(sdk, operation) == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false; failSetopt = true;
        const auto before = transfers;
        CHECK(call(sdk, operation) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call(sdk, operation) == 0 && matches(operation));
        response = "false"; CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
        response = operation == 2 ? trackReply : listReply;
        CHECK(call(sdk, operation) == 0 && matches(operation));
    }
    Json::Value ids(Json::arrayValue); ids.append("vehicle");
    status = 202; response.clear(); responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = listReply;
    CHECK(sdk.get_oa_user_member_devices() == 0 && matches(0) && !sdk.get_json_resp().isMember("jobId"));
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_oa_vendors() == 0 && usedVerbose && sdk.get_json_resp()["legacy"] == true);
    CHECK(captured.url == "https://oa.route4me.com/api/v1/vendors?api_key=key%26value");
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && usedVerbose && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/user.php?api_key=key%26value");
    status = 200; response = trackReply; responseHeaders.clear();
    return sdk.get_oa_member_device_track("id") == 0 && matches(2);
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        DeviceClient sdk("key&value", true);
        passed = requests(sdk) && filtersAndAliases(sdk) && deviceLookup(sdk) && stopLookup(sdk) &&
                 validation(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
