#include "CurlRequestCapture.h"

#include <cstring>
#include <iostream>
#include <set>
#include <sstream>
#include <string_view>
#include <curl/curl.h>
#include <route4me.h>

namespace {
const std::string gateway = "https://api.route4me.com/api.v4/telematics/";
const std::string syncEndpoint = "https://wh.route4me.com/modules/api/v5.0/vehicles/sync/pending";
bool rejectEscape = false;

bool matches(const char* method, const std::string& endpoint,
             const std::set<std::string>& expected, const Json::Value& expectedBody = Json::Value())
{
    const std::string prefix = endpoint + "?";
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
    Json::CharReaderBuilder reader;
    std::istringstream body(capturedRequest.payload);
    std::string errors;
    return Json::parseFromStream(reader, body, &actual, &errors) && actual == expectedBody;
}

bool checkRegistration(CRoute4Me& sdk)
{
    capturedRequest = {};
    sdk.register_telematics_member(Json::Int64(5000000000LL));
    return matches("GET", gateway + "register.php", {"api_key=constructor%26key", "member_id=5000000000"});
}

bool checkConnections(CRoute4Me& sdk)
{
    const char* token = "gateway /?&+#%";
    const char* connection = "connection /?&+#%";
    const std::set<std::string> tokenQuery = {"api_token=gateway%20%2F%3F%26%2B%23%25"};
    auto connectionQuery = tokenQuery;
    connectionQuery.insert("connection_token=connection%20%2F%3F%26%2B%23%25");

    Json::Value data(Json::objectValue);
    data["vendor_id"] = 15;
    data["username"] = "offline user";
    data["password"] = "synthetic & + test value";
    data["validate_remote_credentials"] = false;
    data["vehicle_position_refresh_rate"] = 0;
    data["extension"]["values"] = Json::Value(Json::arrayValue);
    data["extension"]["values"].append("retained");
    data["extension"]["nullable"] = Json::Value();
    const Json::Value original(data);
    for (int i = 0; i < 2; ++i) {
        capturedRequest = {};
        sdk.create_telematics_connection(token, data);
        if (data != original || !matches("POST", gateway + "connections.php", tokenQuery, data))
            return false;
        capturedRequest = {};
        sdk.update_telematics_connection(token, connection, data);
        if (data != original || !matches("PUT", gateway + "connections.php", connectionQuery, data))
            return false;
        capturedRequest = {};
        sdk.get_telematics_connections(token);
        if (!matches("GET", gateway + "connections.php", tokenQuery))
            return false;
        capturedRequest = {};
        sdk.get_telematics_connection(token, connection);
        if (!matches("GET", gateway + "connections.php", connectionQuery))
            return false;
        capturedRequest = {};
        sdk.delete_telematics_connection(token, connection);
        if (!matches("DELETE", gateway + "connections.php", connectionQuery))
            return false;
        capturedRequest = {};
        sdk.get_telematics_vendors_info(token);
        if (!matches("GET", gateway + "vendors.php", tokenQuery))
            return false;
    }
    return true;
}

bool checkSync(CRoute4Me& sdk)
{
    Json::Value vehicle(Json::objectValue);
    vehicle["vehicle_alias"] = "Offline van";
    vehicle["r4m_telematics_gateway_connection_id"] = "synthetic-connection";
    vehicle["r4m_telematics_gateway_vehicle_id"] = "synthetic-vehicle";
    vehicle["vehicle_id"] = "id";
    vehicle["extension"]["enabled"] = false;
    vehicle["extension"]["distance"] = 1.25;
    const Json::Value original(vehicle);
    capturedRequest = {};
    sdk.sync_pending_telematics_data(vehicle);
    if (vehicle != original || !matches("POST", syncEndpoint, {"api_key=constructor%26key"}, original))
        return false;
    capturedRequest = {};
    sdk.get_telematics_connections("different-token");
    return matches("GET", gateway + "connections.php", {"api_token=different-token"});
}

bool checkProductionGateway(CRoute4Me& sdk)
{
    capturedRequest = {};
    sdk.get_telematics_gateway_connections("gateway /?&+#%");
    if (!matches("GET", "https://production-api-telematics.route4me.com/api/connections",
                 {"api_token=gateway%20%2F%3F%26%2B%23%25"}))
        return false;
    capturedRequest = {};
    sdk.get_telematics_connections("v4-token");
    return matches("GET", gateway + "connections.php", {"api_token=v4-token"});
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
    for (const char* missing : {static_cast<const char*>(nullptr), ""}) {
        if (!rejects(sdk, [&] { return sdk.get_telematics_connections(missing); }, CRoute4Me::ERR_PARAM) ||
            !rejects(sdk, [&] { return sdk.get_telematics_gateway_connections(missing); }, CRoute4Me::ERR_PARAM) ||
            !rejects(sdk, [&] { return sdk.get_telematics_connection(missing, "connection"); }, CRoute4Me::ERR_PARAM) ||
            !rejects(sdk, [&] { return sdk.get_telematics_connection("token", missing); }, CRoute4Me::ERR_PARAM) ||
            !rejects(sdk, [&] { return sdk.create_telematics_connection(missing, object); }, CRoute4Me::ERR_PARAM) ||
            !rejects(sdk, [&] { return sdk.update_telematics_connection(missing, "connection", object); }, CRoute4Me::ERR_PARAM) ||
            !rejects(sdk, [&] { return sdk.update_telematics_connection("token", missing, object); }, CRoute4Me::ERR_PARAM) ||
            !rejects(sdk, [&] { return sdk.delete_telematics_connection(missing, "connection"); }, CRoute4Me::ERR_PARAM) ||
            !rejects(sdk, [&] { return sdk.delete_telematics_connection("token", missing); }, CRoute4Me::ERR_PARAM) ||
            !rejects(sdk, [&] { return sdk.get_telematics_vendors_info(missing); }, CRoute4Me::ERR_PARAM))
            return false;
    }
    for (const auto& invalid : {Json::Value(), Json::Value(Json::arrayValue), Json::Value("text"), Json::Value(1)}) {
        if (!rejects(sdk, [&] { return sdk.create_telematics_connection("token", invalid); }, CRoute4Me::ERR_PARAM_TP) ||
            !rejects(sdk, [&] { return sdk.update_telematics_connection("token", "connection", invalid); }, CRoute4Me::ERR_PARAM_TP) ||
            !rejects(sdk, [&] { return sdk.sync_pending_telematics_data(invalid); }, CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    rejectEscape = true;
    const bool rejected = rejects(sdk, [&] { return sdk.get_telematics_connections("encoding-failure"); }, CRoute4Me::ERR_CURL);
    rejectEscape = false;
    if (!rejected)
        return false;
    capturedRequest = {};
    sdk.get_telematics_connections("recovered");
    return matches("GET", gateway + "connections.php", {"api_token=recovered"});
}

bool checkLegacyIsolation(CRoute4Me& sdk)
{
    capturedRequest = {};
    sdk.get_vehicles(1, 2);
    return capturedRequest.method == "GET" && capturedRequest.payload.empty() && capturedRequest.headers.empty() &&
           capturedRequest.url == std::string(CRoute4Me::VEHICLES_SERVICE) + "?api_key=constructor%26key&limit=2&offset=1";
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
        passed = checkRegistration(sdk);
        passed &= checkConnections(sdk);
        passed &= checkSync(sdk);
        passed &= checkProductionGateway(sdk);
        passed &= checkValidation(sdk);
        passed &= checkLegacyIsolation(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Telematics request, validation or isolation check failed\n";
    return passed ? 0 : 1;
}
