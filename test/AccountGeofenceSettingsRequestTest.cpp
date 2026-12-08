#include "SimulatedCurl.h"
#include <iostream>
#include <string>
#include <utility>
#include <vector>
#include <route4me.h>

namespace {
using namespace simulated_curl;
using Fields = std::vector<std::pair<std::string, std::string>>;
Fields fields;
curl_mimepart* namedPart = nullptr;
std::string fieldName;
bool failMimeData = false;

class Client : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    int updateFromResponse()
    {
        return update_account_geofence_settings(m_raw_resp, m_err_msg, m_raw_resp);
    }
};

#define CHECK(condition) do { if (!(condition)) { std::cerr << "Account geofence check failed at line " << __LINE__ << '\n'; return false; } } while (false)

bool matches(const std::string& type, const std::string& size, const std::string& timeOnSite)
{
    CHECK(captured.url == "https://api.route4me.com/actions/myAccount_settings_action.php?api_key=key%26value");
    CHECK(captured.method == "POST" && captured.payload.empty() && captured.headers.empty());
    CHECK(usedMime && !usedVerbose && !usedHeaderCallback && detached());
    CHECK(fields == (Fields{{"geofence_type", type}, {"geofence_size", size}, {"geofence_time_on_site", timeOnSite}}));
    return true;
}

bool requests(Client& sdk)
{
    const std::string type("type\0+?", 7), size("00\0m", 4), timeOnSite("a\0b&", 4);
    response = std::string("saved\0\xff", 7);
    auto before = transfers;
    CHECK(sdk.update_account_geofence_settings(type, size, timeOnSite) == 0);
    CHECK(transfers == before + 1 && matches(type, size, timeOnSite));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp().isNull());

    status = 204;
    response.clear();
    CHECK(sdk.update_account_geofence_settings("", "", "") == 0 && matches("", "", ""));
    CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());

    for (long http : {303L, 422L}) {
        status = http;
        response = R"({"errors":["value from service"]})";
        before = transfers;
        CHECK(sdk.update_account_geofence_settings("circle", "50", "2") == CRoute4Me::ERR_HTTP);
        CHECK(transfers == before + 1 && matches("circle", "50", "2"));
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp().isNull());
    }

    const auto previousBody = sdk.get_raw_resp(), previousError = sdk.get_err_msg();
    CHECK(!previousBody.empty() && !previousError.empty());
    response = R"({"status":true})";
    status = 200;
    CHECK(sdk.updateFromResponse() == 0 && matches(previousBody, previousError, previousBody));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp().isNull());
    return true;
}

bool failuresAndReuse(Client& sdk)
{
    CRoute4Me noKey("");
    const auto before = transfers;
    CHECK(noKey.update_account_geofence_settings("circle", "50", "2") == CRoute4Me::ERR_PARAM);
    failMimeData = true;
    CHECK(sdk.update_account_geofence_settings("circle", "50", "2") == CRoute4Me::ERR_CURL);
    failMimeData = false;
    CHECK(transfers == before && detached() && sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    transferResult = CURLE_RECV_ERROR;
    CHECK(sdk.update_account_geofence_settings("circle", "50", "2") == CRoute4Me::ERR_CURL_RESP);
    transferResult = CURLE_OK;
    CHECK(transfers == before + 1 && matches("circle", "50", "2"));
    response = "ok";
    CHECK(sdk.update_account_geofence_settings("other", "0", "0") == 0 && matches("other", "0", "0"));
    CHECK(sdk.get_raw_resp() == "ok" && sdk.get_json_resp().isNull());
    return true;
}
}

extern "C" curl_mime* __real_curl_mime_init(CURL*);
extern "C" curl_mime* __wrap_curl_mime_init(CURL* handle)
{
    fields.clear();
    namedPart = nullptr;
    return __real_curl_mime_init(handle);
}

extern "C" CURLcode __real_curl_mime_name(curl_mimepart*, const char*);
extern "C" CURLcode __wrap_curl_mime_name(curl_mimepart* part, const char* name)
{
    namedPart = part;
    fieldName = name;
    return __real_curl_mime_name(part, name);
}

extern "C" CURLcode __real_curl_mime_data(curl_mimepart*, const char*, size_t);
extern "C" CURLcode __wrap_curl_mime_data(curl_mimepart* part, const char* value, size_t size)
{
    if (part != namedPart || !value) return CURLE_BAD_FUNCTION_ARGUMENT;
    if (failMimeData && fieldName == "geofence_time_on_site") return CURLE_OUT_OF_MEMORY;
    fields.emplace_back(fieldName, size == CURL_ZERO_TERMINATED ? std::string(value) : std::string(value, size));
    return __real_curl_mime_data(part, value, size);
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        Client sdk("key&value", true);
        passed = requests(sdk) && failuresAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
