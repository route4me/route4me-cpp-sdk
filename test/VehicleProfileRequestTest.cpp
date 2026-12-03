#include "CurlRequestCapture.h"

#include <cstring>
#include <iostream>
#include <set>
#include <sstream>
#include <string_view>
#include <curl/curl.h>
#include <route4me.h>

static_assert(CRoute4Me::REQ_GET == 0 && CRoute4Me::REQ_DELETE == 1 &&
              CRoute4Me::REQ_PUT == 2 && CRoute4Me::REQ_POST == 3 && CRoute4Me::REQ_PATCH == 4);

namespace {
const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/vehicle-profiles";
bool rejectEscape = false;

bool matches(const char* method, const std::string& path,
             const std::set<std::string>& expected, const Json::Value& expectedBody = Json::Value())
{
    const std::string prefix = endpoint + path + "?";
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
    Json::Value actual;
    return Json::Reader().parse(capturedRequest.payload, actual) && actual == expectedBody;
}

bool checkCreate(CRoute4Me& sdk)
{
    Json::Value data(Json::objectValue);
    data["name"] = "Truck \"Urban\"";
    data["root_member_id"] = Json::UInt64(9007199254740991ULL);
    data["height"] = 3.65;
    data["is_default"] = false;
    data["extension"]["flags"] = Json::Value(Json::arrayValue);
    data["extension"]["flags"].append("preserved");
    data["extension"]["nullable"] = Json::Value();
    const Json::Value original = data;
    for (int attempt = 0; attempt < 2; ++attempt) {
        capturedRequest = {};
        sdk.create_vehicle_profile(data);
        if (data != original || !matches("POST", "", {"api_key=constructor%26key"}, original))
            return false;
    }
    return true;
}

bool checkList(CRoute4Me& sdk)
{
    capturedRequest = {};
    sdk.get_vehicle_profiles();
    if (!matches("GET", "", {"api_key=constructor%26key"}))
        return false;

    Json::Value filters(Json::objectValue);
    filters["api_key"] = "ignored";
    filters["with_pagination"] = true;
    filters["page"] = Json::UInt64(5000000000ULL);
    filters["per_page"] = 10;
    filters["perPage"] = 25;
    filters["signed_extension"] = Json::Int64(-5000000000LL);
    filters["unsigned_extension"] = Json::UInt64(18446744073709551615ULL);
    filters["enabled"] = false;
    filters["ratio"] = 1.25;
    filters["scientific"] = 1.0e20;
    filters["empty_option"] = "";
    filters["filter & name"] = "value/?&";
    const Json::Value original = filters;
    for (int attempt = 0; attempt < 2; ++attempt) {
        capturedRequest = {};
        sdk.get_vehicle_profiles(filters);
        if (filters != original || !matches("GET", "", {
            "api_key=constructor%26key", "with_pagination=1", "page=5000000000", "per_page=10",
            "perPage=25", "signed_extension=-5000000000", "unsigned_extension=18446744073709551615",
            "enabled=0", "ratio=1.25", "scientific=1e%2B20", "filter%20%26%20name=value%2F%3F%26"}))
            return false;
    }
    return true;
}

bool checkIndividualOperations(CRoute4Me& sdk)
{
    const char* id = "profile /?#&+%";
    const std::string path = "/profile%20%2F%3F%23%26%2B%25";
    capturedRequest = {};
    sdk.get_vehicle_profile(id);
    if (!matches("GET", path, {"api_key=constructor%26key"}))
        return false;
    capturedRequest = {};
    sdk.delete_vehicle_profile(id);
    if (!matches("DELETE", path, {"api_key=constructor%26key"}))
        return false;

    Json::Value changes(Json::objectValue);
    changes["name"] = "Updated profile";
    changes["weight"] = 0;
    changes["is_default"] = false;
    changes["height_unit"] = "m";
    changes["extension"]["note"] = "line one\nline two";
    const Json::Value original = changes;
    capturedRequest = {};
    sdk.update_vehicle_profile(id, changes);
    if (changes != original || !matches("PATCH", path, {"api_key=constructor%26key"}, changes))
        return false;

    // Reuse after PATCH must clear both its custom method and request body.
    capturedRequest = {};
    sdk.get_vehicle_profiles();
    if (!matches("GET", "", {"api_key=constructor%26key"}))
        return false;
    capturedRequest = {};
    sdk.get_vehicle_profile(".");
    if (!matches("GET", "/%2E", {"api_key=constructor%26key"}))
        return false;
    capturedRequest = {};
    sdk.delete_vehicle_profile("..");
    if (!matches("DELETE", "/%2E%2E", {"api_key=constructor%26key"}))
        return false;
    capturedRequest = {};
    sdk.get_vehicle_profile("caf\xC3\xA9");
    return matches("GET", "/caf%C3%A9", {"api_key=constructor%26key"});
}

template <class Call>
bool rejects(CRoute4Me& sdk, Call call, int expected)
{
    capturedRequest = {};
    return call() == expected && sdk.get_err_code() == expected &&
           !sdk.get_err_msg().empty() && capturedRequest.url.empty();
}

bool checkValidation(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    for (const auto& invalid : {Json::Value(), Json::Value(Json::arrayValue), Json::Value("text"), Json::Value(1)}) {
        if (!rejects(sdk, [&] { return sdk.create_vehicle_profile(invalid); }, CRoute4Me::ERR_PARAM_TP) ||
            !rejects(sdk, [&] { return sdk.update_vehicle_profile("profile", invalid); }, CRoute4Me::ERR_PARAM_TP) ||
            !rejects(sdk, [&] { return sdk.get_vehicle_profiles(invalid); }, CRoute4Me::ERR_SYNTAX))
            return false;
    }
    for (const auto& invalid : {Json::Value(), Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
        Json::Value filters(Json::objectValue);
        filters["extension"] = invalid;
        const Json::Value original = filters;
        if (!rejects(sdk, [&] { return sdk.get_vehicle_profiles(filters); }, CRoute4Me::ERR_PARAM_TP) ||
            filters != original)
            return false;
    }
    for (const char* id : {static_cast<const char*>(nullptr), ""}) {
        if (!rejects(sdk, [&] { return sdk.get_vehicle_profile(id); }, CRoute4Me::ERR_PARAM) ||
            !rejects(sdk, [&] { return sdk.delete_vehicle_profile(id); }, CRoute4Me::ERR_PARAM) ||
            !rejects(sdk, [&] { return sdk.update_vehicle_profile(id, object); }, CRoute4Me::ERR_PARAM))
            return false;
    }
    rejectEscape = true;
    const bool rejected = rejects(sdk, [&] { return sdk.get_vehicle_profile("encoding-failure"); }, CRoute4Me::ERR_CURL);
    rejectEscape = false;
    if (!rejected)
        return false;
    capturedRequest = {};
    sdk.get_vehicle_profiles();
    return matches("GET", "", {"api_key=constructor%26key"});
}

bool checkLegacyCompatibility(CRoute4Me& sdk)
{
    Json::Value changes(Json::objectValue);
    changes["name"] = "PATCH before legacy requests";
    capturedRequest = {};
    sdk.update_vehicle_profile("profile", changes);
    if (!matches("PATCH", "/profile", {"api_key=constructor%26key"}, changes))
        return false;
    capturedRequest = {};
    sdk.get_vehicles(5, 10);
    if (capturedRequest.method != "GET" || !capturedRequest.payload.empty() || !capturedRequest.headers.empty() ||
        capturedRequest.url != std::string(CRoute4Me::VEHICLES_SERVICE) + "?api_key=constructor%26key&limit=10&offset=5")
        return false;

    Json::Value contact(Json::objectValue);
    contact["address_alias"] = "Depot";
    capturedRequest = {};
    sdk.update_address_book_contacts("123", contact);
    Json::Value actual;
    return capturedRequest.method == "PUT" && capturedRequest.headers.empty() &&
           Json::Reader().parse(capturedRequest.payload, actual) && actual == contact;
}
} // namespace

extern "C" char *__real_curl_easy_escape(CURL *, const char *, int);
extern "C" char *__wrap_curl_easy_escape(CURL *handle, const char *input, int length)
{
    const size_t size = length == 0 ? std::strlen(input) : static_cast<size_t>(length);
    if (rejectEscape && std::string_view(input, size) == "encoding-failure")
        return nullptr;
    return __real_curl_easy_escape(handle, input, length);
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("constructor&key");
        passed = checkCreate(sdk);
        passed &= checkList(sdk);
        passed &= checkIndividualOperations(sdk);
        passed &= checkValidation(sdk);
        passed &= checkLegacyCompatibility(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Vehicle profile request, validation or compatibility check failed\n";
    return passed ? 0 : 1;
}
