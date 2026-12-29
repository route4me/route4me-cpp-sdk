#include "CurlRequestCapture.h"

#include <iostream>
#include <set>
#include <sstream>
#include <route4me.h>

namespace {
const std::string calendar = "https://api.route4me.com/api/schedule_calendar_data.php";
const std::string schedules = "https://wh.route4me.com/modules/api/v5.0/recurring-routes/schedules";
const std::string routes = "https://wh.route4me.com/modules/api/v5.0/recurring-routes/route-schedules";
const std::set<std::string> authentication = {"api_key=constructor%26key"};

bool matches(const char* method, const std::string& endpoint,
             const std::set<std::string>& query, const Json::Value& expectedBody = Json::Value())
{
    const std::string prefix = endpoint + "?";
    const std::vector<std::string> headers = {"Content-Type: application/json", "Accept: application/json"};
    if (capturedRequest.method != method || !capturedRequest.url.starts_with(prefix) ||
        capturedRequest.headers != headers)
        return false;
    std::istringstream input(capturedRequest.url.substr(prefix.size()));
    std::set<std::string> fields;
    std::string field;
    while (std::getline(input, field, '&')) {
        if (!fields.insert(field).second)
            return false;
    }
    if (fields != query)
        return false;
    if (expectedBody.isNull())
        return capturedRequest.payload.empty();
    Json::Value body;
    std::istringstream payload(capturedRequest.payload);
    std::string errors;
    return Json::parseFromStream(Json::CharReaderBuilder(), payload, &body, &errors) && body == expectedBody;
}

bool checkCalendar(CRoute4Me& sdk)
{
    capturedRequest = {};
    sdk.get_schedule_calendar();
    if (!matches("GET", calendar, authentication))
        return false;
    Json::Value numeric(Json::objectValue);
    numeric["extension_number"] = 1e31;
    const Json::Value numericOriginal = numeric;
    capturedRequest = {};
    sdk.get_schedule_calendar(numeric);
    if (numeric != numericOriginal || capturedRequest.url.find("extension_number=") == std::string::npos ||
        capturedRequest.url.find("%2B") == std::string::npos || capturedRequest.url.find('+') != std::string::npos)
        return false;
    Json::Value filters(Json::objectValue);
    filters["date_from_string"] = "2026-12-01";
    filters["date_to_string"] = "2026-12-31";
    filters["timezone_offset_minutes"] = -300;
    filters["member_id"] = Json::Int64(5000000000LL);
    filters["orders"] = true;
    filters["ab"] = false;
    filters["routes_count"] = true;
    filters["api_key"] = "ignored";
    filters["extension"] = "value & more";
    const Json::Value original = filters;
    for (int attempt = 0; attempt < 2; ++attempt) {
        capturedRequest = {};
        sdk.get_schedule_calendar(filters);
        if (filters != original || !matches("GET", calendar, {"api_key=constructor%26key",
            "date_from_string=2026-12-01", "date_to_string=2026-12-31", "timezone_offset_minutes=-300",
            "member_id=5000000000", "orders=true", "ab=false", "routes_count=true",
            "extension=value%20%26%20more"}))
            return false;
    }
    return true;
}

bool checkSchedules(CRoute4Me& sdk)
{
    Json::Value schedule(Json::objectValue);
    schedule["name"] = "A \"scheduled\" route";
    schedule["timezone"] = "America/New_York";
    schedule["schedule"] = R"({"enabled":true,"mode":"daily","daily":{"every":2}})";
    schedule["schedule_blacklist"][0] = "2026-12-25";
    schedule["extension"]["enabled"] = true;
    const Json::Value original = schedule;
    capturedRequest = {};
    sdk.update_schedule("schedule/a?#%", schedule);
    if (schedule != original || !matches("PUT", schedules + "/schedule%2Fa%3F%23%25", authentication, schedule))
        return false;

    Json::Value route(Json::objectValue);
    route["schedule_uid"] = "schedule-1";
    route["member_id"] = Json::Int64(5000000000LL);
    route["vehicle_id"] = "vehicle-1";
    const Json::Value routeOriginal = route;
    capturedRequest = {};
    sdk.update_route_schedule("route/a?#%", route);
    if (route != routeOriginal || !matches("PUT", routes + "/route%2Fa%3F%23%25", authentication, route))
        return false;
    capturedRequest = {};
    sdk.delete_route_schedule("route/a?#%");
    if (!matches("DELETE", routes + "/route%2Fa%3F%23%25", authentication))
        return false;
    capturedRequest = {};
    // The deprecated method sends the delete_route_schedule request.
    sdk.delete_route_schedule_items("route/a?#%");
    if (!matches("DELETE", routes + "/route%2Fa%3F%23%25", authentication))
        return false;
    capturedRequest = {};
    sdk.delete_route_schedule_items("..");
    if (!matches("DELETE", routes + "/%2E%2E", authentication))
        return false;
    capturedRequest = {};
    sdk.get_route_schedules();
    return matches("GET", routes, authentication);
}

bool rejected(CRoute4Me& sdk, int result, int expected)
{
    return result == expected && sdk.get_err_code() == expected && !sdk.get_err_msg().empty() &&
        capturedRequest.url.empty();
}

bool checkInvalid(CRoute4Me& sdk)
{
    Json::Value object(Json::objectValue);
    for (const char* id : {static_cast<const char*>(nullptr), ""}) {
        capturedRequest = {};
        if (!rejected(sdk, sdk.update_schedule(id, object), CRoute4Me::ERR_PARAM) ||
            !rejected(sdk, sdk.update_route_schedule(id, object), CRoute4Me::ERR_PARAM) ||
            !rejected(sdk, sdk.delete_route_schedule(id), CRoute4Me::ERR_PARAM) ||
            !rejected(sdk, sdk.delete_route_schedule_items(id), CRoute4Me::ERR_PARAM))
            return false;
    }
    for (const auto& value : {Json::Value(), Json::Value(Json::arrayValue), Json::Value("text")}) {
        capturedRequest = {};
        if (!rejected(sdk, sdk.get_schedule_calendar(value), CRoute4Me::ERR_SYNTAX) ||
            !rejected(sdk, sdk.update_schedule("schedule-1", value), CRoute4Me::ERR_SYNTAX) ||
            !rejected(sdk, sdk.update_route_schedule("route-1", value), CRoute4Me::ERR_SYNTAX))
            return false;
    }
    for (const char* field : {"date_from_string", "date_to_string", "member_id", "timezone_offset_minutes",
                              "orders", "ab", "routes_count", "extension"}) {
        Json::Value filters(Json::objectValue);
        filters[field] = Json::Value(Json::arrayValue);
        capturedRequest = {};
        if (!rejected(sdk, sdk.get_schedule_calendar(filters), CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    Json::Value filters(Json::objectValue);
    filters["routes_count"] = "true";
    capturedRequest = {};
    if (!rejected(sdk, sdk.get_schedule_calendar(filters), CRoute4Me::ERR_PARAM_TP))
        return false;
    sdk.get_route_schedules();
    return matches("GET", routes, authentication);
}
} // namespace

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("constructor&key");
        passed = checkCalendar(sdk);
        if (!passed)
            std::cerr << "Calendar query check failed\n";
        if (passed && !(passed = checkSchedules(sdk)))
            std::cerr << "Recurring schedule request check failed\n";
        if (passed && !(passed = checkInvalid(sdk)))
            std::cerr << "Schedule input validation check failed\n";
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Schedule request contract or input validation failed\n";
    return passed ? 0 : 1;
}
