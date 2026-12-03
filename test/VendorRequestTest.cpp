#include "CurlRequestCapture.h"

#include <iostream>
#include <set>
#include <sstream>
#include <route4me.h>

namespace {
const std::string catalog = "https://telematics.route4me.com/api/vendors.php";
const std::string oa = "https://oa.route4me.com/api/v1/vendors";

bool matches(const std::string& endpoint, const std::set<std::string>& expected)
{
    const std::string prefix = endpoint + "?";
    const std::vector<std::string> headers = {"Content-Type: application/json", "Accept: application/json"};
    if (capturedRequest.method != "GET" || !capturedRequest.payload.empty() ||
        capturedRequest.headers != headers || !capturedRequest.url.starts_with(prefix))
        return false;
    std::set<std::string> fields;
    std::istringstream query(capturedRequest.url.substr(prefix.size()));
    std::string field;
    while (std::getline(query, field, '&')) {
        if (!fields.insert(field).second)
            return false;
    }
    return fields == expected;
}

bool checkOperations(CRoute4Me& sdk)
{
    capturedRequest = {};
    sdk.get_telematics_vendors();
    if (!matches(catalog, {"api_key=constructor%26key"}))
        return false;
    capturedRequest = {};
    sdk.get_telematics_vendor("vendor /&1");
    if (!matches(catalog, {"api_key=constructor%26key", "vendor_id=vendor%20%2F%261"}))
        return false;
    capturedRequest = {};
    sdk.compare_telematics_vendors("1,2,30");
    if (!matches(catalog, {"api_key=constructor%26key", "vendors=1%2C2%2C30"}))
        return false;
    capturedRequest = {};
    sdk.get_oa_vendors();
    return matches(oa, {"api_key=constructor%26key"});
}

bool checkSearches(CRoute4Me& sdk)
{
    // Search text and keyword rows use the same documented s parameter.
    for (const char* name : {"s", "country", "size", "feature"}) {
        Json::Value filters(Json::objectValue);
        filters[name] = "value &/?";
        capturedRequest = {};
        sdk.search_telematics_vendors(filters);
        if (!matches(catalog, {"api_key=constructor%26key", std::string(name) + "=value%20%26%2F%3F"}))
            return false;
    }
    for (const Json::Value& flag : {Json::Value(false), Json::Value(true), Json::Value(0), Json::Value(1)}) {
        Json::Value filters(Json::objectValue);
        filters["is_integrated"] = flag;
        capturedRequest = {};
        sdk.search_telematics_vendors(filters);
        if (!matches(catalog, {"api_key=constructor%26key", flag.asBool() ? "is_integrated=1" : "is_integrated=0"}))
            return false;
    }

    Json::Value filters(Json::objectValue);
    filters["s"] = "Fleet & GPS";
    filters["country"] = "GB";
    filters["size"] = "global";
    filters["feature"] = "vehicle_tracking";
    filters["is_integrated"] = 1;
    filters["page"] = Json::UInt64(5000000000ULL);
    filters["per_page"] = 15;
    filters["api_key"] = Json::Value(Json::arrayValue);
    filters["extension & name"] = std::string("a\0b", 3);
    filters["scientific"] = 1.0e20;
    filters["empty"] = "";
    const Json::Value original = filters;
    for (int repeat = 0; repeat < 2; ++repeat) {
        capturedRequest = {};
        sdk.search_telematics_vendors(filters);
        if (filters != original || !matches(catalog, {
            "api_key=constructor%26key", "s=Fleet%20%26%20GPS", "country=GB", "size=global",
            "feature=vehicle_tracking", "is_integrated=1", "page=5000000000", "per_page=15",
            "extension%20%26%20name=a%00b", "scientific=1e%2B20"}))
            return false;
    }
    return true;
}

template <class Call>
bool rejects(CRoute4Me& sdk, Call call, int expected)
{
    capturedRequest = {};
    return call() == expected && sdk.get_err_code() == expected &&
           !sdk.get_err_msg().empty() && capturedRequest.url.empty();
}

bool checkInvalid(CRoute4Me& sdk)
{
    for (const char* id : {static_cast<const char*>(nullptr), ""}) {
        if (!rejects(sdk, [&] { return sdk.get_telematics_vendor(id); }, CRoute4Me::ERR_PARAM) ||
            !rejects(sdk, [&] { return sdk.compare_telematics_vendors(id); }, CRoute4Me::ERR_PARAM))
            return false;
    }
    for (const Json::Value& value : {Json::Value(), Json::Value("text"), Json::Value(Json::arrayValue)}) {
        if (!rejects(sdk, [&] { return sdk.search_telematics_vendors(value); }, CRoute4Me::ERR_SYNTAX))
            return false;
    }
    for (const char* field : {"s", "country", "size", "feature", "vendors"}) {
        Json::Value filters(Json::objectValue);
        filters[field] = 1;
        if (!rejects(sdk, [&] { return sdk.search_telematics_vendors(filters); }, CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    for (const char* field : {"page", "per_page"}) {
        Json::Value filters(Json::objectValue);
        filters[field] = -1;
        if (!rejects(sdk, [&] { return sdk.search_telematics_vendors(filters); }, CRoute4Me::ERR_PARAM))
            return false;
        for (const Json::Value& value : {Json::Value(1.0), Json::Value(true), Json::Value("1")}) {
            filters[field] = value;
            if (!rejects(sdk, [&] { return sdk.search_telematics_vendors(filters); }, CRoute4Me::ERR_PARAM_TP))
                return false;
        }
    }
    for (const Json::Value& value : {Json::Value(-1), Json::Value(2)}) {
        Json::Value filters(Json::objectValue);
        filters["is_integrated"] = value;
        if (!rejects(sdk, [&] { return sdk.search_telematics_vendors(filters); }, CRoute4Me::ERR_PARAM))
            return false;
    }
    for (const Json::Value& value : {Json::Value(), Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
        Json::Value filters(Json::objectValue);
        filters["extension"] = value;
        const Json::Value original = filters;
        if (!rejects(sdk, [&] { return sdk.search_telematics_vendors(filters); }, CRoute4Me::ERR_PARAM_TP) ||
            filters != original)
            return false;
    }
    return true;
}

bool checkLegacy(CRoute4Me& sdk)
{
    sdk.get_oa_vendors();
    capturedRequest = {};
    sdk.get_vehicles(5, 10);
    return capturedRequest.method == "GET" && capturedRequest.payload.empty() &&
           capturedRequest.headers.empty() && capturedRequest.url ==
               "https://www.route4me.com/api/vehicles/view_vehicles.php?api_key=constructor%26key&limit=10&offset=5";
}
} // namespace

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("constructor&key");
        passed = checkOperations(sdk);
        passed &= checkSearches(sdk);
        passed &= checkInvalid(sdk);
        passed &= checkOperations(sdk);
        passed &= checkLegacy(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Vendor request contract or validation is incorrect\n";
    return passed ? 0 : 1;
}
