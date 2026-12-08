#include "CurlRequestCapture.h"

#include <cstring>
#include <iostream>
#include <limits>
#include <set>
#include <sstream>
#include <string_view>
#include <curl/curl.h>
#include <route4me.h>

namespace {
bool rejectEscape = false;
std::string rejectedComponent;
size_t escapeCalls = 0;

bool checkStreet(CRoute4Me& sdk, const AddressData& address, const std::string& path,
                 int offset = -1, int limit = -1)
{
    capturedRequest = {};
    sdk.get_street_address(address, offset, limit);
    return capturedRequest.method == "GET" && capturedRequest.payload.empty() &&
           capturedRequest.url == std::string(CRoute4Me::STREET_SERVICE) + path + "?api_key=test";
}

bool checkQuery(CRoute4Me& sdk)
{
    Json::Value props(Json::objectValue);
    props["space &=%?#/+"] = "value &=%?#/+";
    props["caf\xC3\xA9"] = "Montr\xC3\xA9" "al";
    props[std::string("key\0tail", 8)] = std::string("v\0tail", 6);
    props[""] = "empty-key";
    props["limit"] = 10;
    props["offset"] = 0;
    props["enabled"] = true;
    props["disabled"] = false;
    props["signed"] = -3;
    props["min-signed"] = std::numeric_limits<Json::Int64>::min();
    props["large-signed"] = Json::Int64{5000000000};
    props["max-unsigned"] = std::numeric_limits<Json::UInt64>::max();
    props["ratio"] = 1.25;
    props["empty-value"] = "";
    props["default-empty-value"] = Json::Value(Json::stringValue);
    capturedRequest = {};
    sdk.get_route_q(props);

    const std::string prefix = std::string(CRoute4Me::R4_API_HOST) + "?";
    if (capturedRequest.method != "GET" || !capturedRequest.payload.empty() ||
        !capturedRequest.url.starts_with(prefix))
        return false;
    std::set<std::string> fields;
    std::istringstream query(capturedRequest.url.substr(prefix.size()));
    std::string field;
    while (std::getline(query, field, '&')) {
        if (!fields.insert(field).second)
            return false;
    }
    return fields == std::set<std::string>{
        "space%20%26%3D%25%3F%23%2F%2B=value%20%26%3D%25%3F%23%2F%2B",
        "caf%C3%A9=Montr%C3%A9al", "key%00tail=v%00tail", "=empty-key",
        "api_key=test", "limit=10", "offset=0", "enabled=1", "disabled=0",
        "signed=-3", "ratio=1.25", "min-signed=-9223372036854775808",
        "large-signed=5000000000", "max-unsigned=18446744073709551615"
    };
}

bool checkPlainQueryNames(CRoute4Me& sdk, unsigned count)
{
    Json::Value props(Json::objectValue);
    std::string expected = std::string(CRoute4Me::R4_API_HOST) + "?api_key=test";
    for (unsigned i = 0; i < count; ++i) {
        // Equal-width suffixes keep lexical order identical to insertion order.
        const std::string name = "field-A_z.0~" + std::to_string(1000 + i);
        props[name] = true;
        expected += "&" + name + "=1";
    }
    capturedRequest = {};
    escapeCalls = 0;
    sdk.get_route_q(props);
    if (capturedRequest.method != "GET" || capturedRequest.url != expected || !capturedRequest.payload.empty())
        return false;
    // The only string value is the API key. All names are already valid URL bytes.
    if (escapeCalls > 1) {
        std::cerr << count + 1 << " plain query names required " << escapeCalls
                  << " libcurl escape calls in total; expected at most one\n";
        return false;
    }
    return true;
}

bool checkStreetFailure(CRoute4Me& sdk, const char *component)
{
    rejectedComponent = component;
    rejectEscape = true;
    capturedRequest = {};
    const int result = sdk.get_street_address(AddressData{"postal", "building"});
    rejectEscape = false;
    return result == CRoute4Me::ERR_CURL && !sdk.get_err_msg().empty() &&
           capturedRequest.url.empty();
}

bool checkQueryFailure(CRoute4Me& sdk, const char *component)
{
    Json::Value props(Json::objectValue);
    props["query/name"] = "query-value";
    rejectedComponent = component;
    rejectEscape = true;
    capturedRequest = {};
    const int result = sdk.get_route_q(props);
    rejectEscape = false;
    return result == CRoute4Me::ERR_CURL && !sdk.get_err_msg().empty() &&
           capturedRequest.url.empty();
}
} // namespace

extern "C" char *__real_curl_easy_escape(CURL *, const char *, int);
extern "C" char *__wrap_curl_easy_escape(CURL *handle, const char *input, int length)
{
    ++escapeCalls;
    const size_t size = length == 0 ? std::strlen(input) : static_cast<size_t>(length);
    if (rejectEscape && std::string_view(input, size) == rejectedComponent)
        return nullptr;
    return __real_curl_easy_escape(handle, input, length);
}

int main()
{
    CRoute4Me::init();
    bool passed = true;
    {
        CRoute4Me sdk("test");
        passed &= checkStreet(sdk, {"00601", "17"}, "service/00601/17/5/10/", 5, 10);
        passed &= checkStreet(sdk, {"SW1A 1AA/%?#&+", "12 A/B?#&+%"},
            "service/SW1A%201AA%2F%25%3F%23%26%2B/12%20A%2FB%3F%23%26%2B%25/");
        passed &= checkStreet(sdk, {"caf\xC3\xA9", "\xC3\xA9tage"},
            "service/caf%C3%A9/%C3%A9tage/");
        passed &= checkStreet(sdk, {std::string("12\0AB", 5), std::string("7\0B", 3)},
            "service/12%00AB/7%00B/");
        passed &= checkStreet(sdk, {"A B", ""}, "zipcode/A%20B/");
        passed &= checkStreet(sdk, {"", ""}, "zipcode//");
        passed &= checkQuery(sdk);
        passed &= checkPlainQueryNames(sdk, 0);
        passed &= checkPlainQueryNames(sdk, 256);
        passed &= checkStreetFailure(sdk, "postal");
        passed &= checkStreetFailure(sdk, "building");
        passed &= checkQueryFailure(sdk, "query/name");
        passed &= checkQueryFailure(sdk, "query-value");
        // A failed encoding must not poison the next request on the same client.
        passed &= checkStreet(sdk, {"00601", "17"}, "service/00601/17/");
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "URL component encoding or failure handling is incorrect\n";
    return passed ? 0 : 1;
}
