#include "CurlRequestCapture.h"

#include <iostream>
#include <set>
#include <sstream>
#include <route4me.h>

static bool matches(const char* method, const std::set<std::string>& expected,
                    const Json::Value& expectedBody = Json::Value())
{
    const std::string prefix = "https://www.route4me.com/api.v4/activity_feed.php?";
    const std::vector<std::string> headers = {"Content-Type: application/json", "Accept: application/json"};
    if (capturedRequest.method != method || !capturedRequest.url.starts_with(prefix) ||
        capturedRequest.headers != headers)
        return false;
    std::set<std::string> fields;
    std::istringstream query(capturedRequest.url.substr(prefix.size()));
    std::string field;
    while (std::getline(query, field, '&')) {
        if (!fields.insert(field).second)
            return false;
    }
    if (fields != expected)
        return false;
    if (expectedBody.isNull())
        return capturedRequest.payload.empty();
    Json::Value body;
    return Json::Reader().parse(capturedRequest.payload, body) && body == expectedBody;
}

static bool checkReads(CRoute4Me& sdk)
{
    capturedRequest = {};
    sdk.get_activity_feed();
    if (!matches("GET", {"api_key=test"}))
        return false;

    Json::Value filters(Json::objectValue);
    filters["activity_type"] = "user_message";
    sdk.get_activity_feed(filters);
    if (!matches("GET", {"api_key=test", "activity_type=user_message"}))
        return false;
    filters["route_id"] = "route & 123";
    filters["activity_type"] = "delete-destination";
    sdk.get_activity_feed(filters);
    if (!matches("GET", {"api_key=test", "activity_type=delete-destination", "route_id=route%20%26%20123"}))
        return false;

    filters["api_key"] = "ignored";
    filters["device_id"] = "device/1";
    filters["member_id"] = Json::Int64(5000000000LL);
    filters["limit"] = Json::UInt(25);
    filters["offset"] = 0;
    filters["team"] = "true";
    filters["start"] = Json::Int64(2200000000LL);
    filters["end"] = Json::Int64(2300000000LL);
    filters["activity_message"] = "arrived & ready";
    filters["cursor"] = "next/page";
    filters["extension_enabled"] = true;
    const Json::Value original = filters;
    for (int attempt = 0; attempt < 2; ++attempt) {
        capturedRequest = {};
        sdk.get_activity_feed(filters);
        if (filters != original || !matches("GET", {"api_key=test", "activity_type=delete-destination",
            "route_id=route%20%26%20123", "device_id=device%2F1", "member_id=5000000000",
            "limit=25", "offset=0", "team=true", "start=2200000000", "end=2300000000",
            "activity_message=arrived%20%26%20ready", "cursor=next%2Fpage", "extension_enabled=1"}))
            return false;
    }
    return true;
}

static bool checkWrites(CRoute4Me& sdk)
{
    Json::Value body(Json::objectValue);
    body["route_id"] = "route-123";
    body["activity_message"] = "A \"quoted\" message\nnext line & text";
    for (const char* type : {"user_message", "custom_activity"}) {
        body["activity_type"] = type;
        sdk.log_activity("route-123", type, body["activity_message"].asCString());
        if (!matches("POST", {"api_key=test"}, body))
            return false;
    }
    sdk.get_activity_feed();
    return matches("GET", {"api_key=test"});
}

static bool rejects(CRoute4Me& sdk, const Json::Value& filters, int expected)
{
    capturedRequest = {};
    const Json::Value original = filters;
    return sdk.get_activity_feed(filters) == expected && sdk.get_err_code() == expected &&
        !sdk.get_err_msg().empty() && capturedRequest.url.empty() && filters == original;
}

static bool checkValidation(CRoute4Me& sdk)
{
    for (const auto& value : {Json::Value(), Json::Value(Json::arrayValue), Json::Value("text")}) {
        if (!rejects(sdk, value, CRoute4Me::ERR_SYNTAX))
            return false;
    }
    for (const char* field : {"route_id", "activity_type", "device_id", "team", "activity_message"}) {
        Json::Value filters(Json::objectValue);
        filters[field] = 1;
        if (!rejects(sdk, filters, CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    for (const char* field : {"member_id", "limit", "offset", "start", "end"}) {
        for (const auto& value : {Json::Value("1"), Json::Value(1.5), Json::Value(true), Json::Value()}) {
            Json::Value filters(Json::objectValue);
            filters[field] = value;
            if (!rejects(sdk, filters, CRoute4Me::ERR_PARAM_TP))
                return false;
        }
    }
    for (const char* field : {"limit", "offset"}) {
        Json::Value filters(Json::objectValue);
        filters[field] = -1;
        if (!rejects(sdk, filters, CRoute4Me::ERR_PARAM))
            return false;
    }
    for (const auto& value : {Json::Value(), Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
        Json::Value filters(Json::objectValue);
        filters["extension"] = value;
        if (!rejects(sdk, filters, CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    for (int missing = 0; missing < 3; ++missing) {
        const char* args[] = {"route-123", "user_message", "message"};
        args[missing] = nullptr;
        capturedRequest = {};
        if (sdk.log_activity(args[0], args[1], args[2]) != CRoute4Me::ERR_PARAM ||
            sdk.get_err_code() != CRoute4Me::ERR_PARAM || sdk.get_err_msg().empty() ||
            !capturedRequest.url.empty())
            return false;
    }
    sdk.get_activity_feed();
    return matches("GET", {"api_key=test"});
}

static bool checkLegacyEndpoint(CRoute4Me& sdk)
{
    const std::string prefix = "https://www.route4me.com/api/get_activities.php?";
    sdk.get_activities_by_type("user_message");
    if (capturedRequest.method != "GET" || !capturedRequest.url.starts_with(prefix) ||
        !capturedRequest.headers.empty())
        return false;
    sdk.log_custom_activity("route-123", "user_message", "message");
    return capturedRequest.method == "POST" && capturedRequest.url.starts_with(prefix) &&
        capturedRequest.headers.empty();
}

static bool checkAccountActivities(CRoute4Me& sdk)
{
    const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/activity/feed?";
    auto isPage = [&](const std::string& expected) {
        return capturedRequest.method == "GET" && capturedRequest.payload.empty() &&
               capturedRequest.url == endpoint + expected;
    };
    sdk.get_account_activities();
    if (!isPage("api_key=test&limit=30&offset=0"))
        return false;
    capturedRequest = {};
    if (sdk.get_account_activities(-1, 30) != CRoute4Me::ERR_PARAM ||
        sdk.get_account_activities(0, -1) != CRoute4Me::ERR_PARAM || !capturedRequest.url.empty())
        return false;
    sdk.get_account_activities(40, 20);
    return isPage("api_key=test&limit=20&offset=40");
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("test");
        passed = checkReads(sdk) && checkWrites(sdk) && checkValidation(sdk) &&
                 checkAccountActivities(sdk) && checkLegacyEndpoint(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Activity feed request, validation or legacy compatibility check failed\n";
    return passed ? 0 : 1;
}
