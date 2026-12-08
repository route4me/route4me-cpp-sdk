#include "SimulatedCurl.h"

#include <iostream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "Gateway check failed at line " << __LINE__ << '\n'; return false; } } while (false)
const std::string base = "https://production-api-telematics.route4me.com/api/connections";
const char* token = "token /&+?#";
const char* suffixes[] = {"", "/locations", "/resync"};

int call(CRoute4Me& sdk, int operation, const char* api = token, const char* connection = "connection")
{
    if (operation == 0) return sdk.get_telematics_connection_vehicles(api, connection);
    if (operation == 1) return sdk.get_telematics_vehicle_locations(api, connection);
    return sdk.resync_telematics_vehicles(api, connection);
}

bool matches(int operation, const std::string& encoded = "connection")
{
    return captured.method == "GET" && captured.payload.empty() &&
        captured.url == base + "/" + encoded + "/vehicles" + suffixes[operation] + "?api_token=token%20%2F%26%2B%3F%23" &&
        captured.headers == std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} &&
        !usedMime && !usedHeaderCallback && detached();
}

bool requests(CRoute4Me& sdk)
{
    for (int operation = 0; operation < 3; ++operation) {
        response = operation == 2 ? R"({"status":"OK","extension":{"acknowledged":true,"nullable":null}})" :
            R"([{"vehicle_id":"0001","EventDateTime":"2030-01-01T00:00:00Z","Speed":0,"Latitude":-33.25,"Longitude":151.5,"custom_data":{"counter":18446744073709551615,"tags":["same","same"],"nullable":null}}])";
        for (const auto& id : {std::pair{"connection", "connection"}, std::pair{"a /+?&#%", "a%20%2F%2B%3F%26%23%25"},
                std::pair{".", "%2E"}, std::pair{"..", "%2E%2E"}, std::pair{"caf\xc3\xa9", "caf%C3%A9"}}) {
            const auto before = transfers;
            CHECK(call(sdk, operation, token, id.first) == 0 && transfers == before + 1 && matches(operation, id.second));
            CHECK(sdk.get_raw_resp() == response);
            const auto& reply = sdk.get_json_resp();
            if (operation == 2) CHECK(reply["status"] == "OK" && reply["extension"].isMember("nullable"));
            else CHECK(reply[0]["custom_data"]["counter"].asUInt64() == Json::UInt64(18446744073709551615ULL) &&
                       reply[0]["Latitude"].asDouble() == -33.25 && reply[0]["custom_data"]["tags"].size() == 2);
        }
        if (operation != 2) {
            response = "[]";
            CHECK(call(sdk, operation) == 0 && sdk.get_json_resp().empty());
        }
    }
    CRoute4Me noConstructorKey("");
    response = "[]";
    CHECK(call(noConstructorKey, 0) == 0 && matches(0));
    // The existing collection read keeps its public behavior and token-only query.
    CHECK(sdk.get_telematics_gateway_connections(token) == 0 && captured.url == base + "?api_token=token%20%2F%26%2B%3F%23");
    return captured.method == "GET" && captured.payload.empty() && sdk.get_json_resp().isArray();
}

bool infoReads(CRoute4Me& sdk)
{
    const char* api = "info &";
    const std::string host = "https://production-api-telematics.route4me.com/api/info/";
    const std::string auth = "?api_token=info%20%26";
    response = R"([{"vehicle_id":"001","extra":null}])";
    CHECK(sdk.get_telematics_info_vehicles(api) == 0 && captured.url == host + "vehicles" + auth);
    CHECK(captured.method == "GET" && captured.payload.empty() && sdk.get_json_resp()[0]["vehicle_id"] == "001");
    response = R"({"vehicle_id":"001","custom_data":{"flag":false}})";
    CHECK(sdk.get_telematics_info_vehicle(api, "v /&") == 0 && captured.url == host + "vehicle/v%20%2F%26" + auth);
    CHECK(sdk.get_json_resp()["custom_data"]["flag"] == false && detached());
    response = R"([{"speed":0,"timestamp":5000000000}])";
    CHECK(sdk.get_telematics_info_vehicle_track(api, "..") == 0 && captured.url == host + "vehicle/%2E%2E/track" + auth);
    CHECK(sdk.get_json_resp()[0]["timestamp"].asInt64() == 5000000000LL && !usedMime && detached());
    const auto before = transfers;
    CHECK(sdk.get_telematics_info_vehicles(nullptr) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_telematics_info_vehicle(api, nullptr) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_telematics_info_vehicle_track(api, "") == CRoute4Me::ERR_PARAM && transfers == before);
    response = "{}";
    CHECK(sdk.get_telematics_info_vehicles(api) == CRoute4Me::ERR_JSON);
    CHECK(sdk.get_telematics_info_vehicle_track(api, "v") == CRoute4Me::ERR_JSON);
    response = "[]";
    CHECK(sdk.get_telematics_info_vehicle(api, "v") == CRoute4Me::ERR_JSON);
    status = 403;
    CHECK(sdk.get_telematics_info_vehicle(api, "v") == CRoute4Me::ERR_HTTP && detached());
    status = 200;
    return sdk.get_telematics_info_vehicle_track(api, "v") == 0 && sdk.get_json_resp().empty() && detached();
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (int operation = 0; operation < 3; ++operation) {
        for (const char* missing : {static_cast<const char*>(nullptr), ""}) {
            CHECK(call(sdk, operation, missing) == CRoute4Me::ERR_PARAM);
            CHECK(call(sdk, operation, token, missing) == CRoute4Me::ERR_PARAM);
        }
        CHECK(call(sdk, operation, "escape-failure") == CRoute4Me::ERR_CURL);
        CHECK(call(sdk, operation, token, "escape-failure") == CRoute4Me::ERR_CURL);
        CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty() && !sdk.get_err_msg().empty());
    }
    return transfers == before && detached();
}

bool registerVendor(CRoute4Me& sdk)
{
    const std::string base = "https://production-api-telematics.route4me.com/api?api_key=constructor%26key&is_virtual=";
    response = R"({"api_token":"fixture","id":7,"extra":null})";
    CHECK(sdk.register_telematics_vendor_account(5000000000LL, true) == 0);
    CHECK(captured.url == base + "true&member_id=5000000000" && captured.method == "GET" && captured.payload.empty());
    CHECK(sdk.get_json_resp()["id"] == 7 && sdk.get_json_resp().isMember("extra") && detached());
    response = "{}";
    CHECK(sdk.register_telematics_vendor_account(1, false) == CRoute4Me::ERR_JSON && captured.url == base + "false&member_id=1");
    status = 403;
    CHECK(sdk.register_telematics_vendor_account(1, true) == CRoute4Me::ERR_HTTP && detached());
    status = 200;
    response = R"({"api_token":"fixture"})";
    return sdk.register_telematics_vendor_account(1, false) == 0 && detached();
}

bool v5Connections()
{
    CRoute4Me sdk("constructor&key", true);
    const std::string url = "https://wh.route4me.com/modules/api/v5.0/telematics/connections?api_key=constructor%26key";
    response = R"([{"connection_token":"filter /&+?","extra":{"tags":["a","a"],"value":null}}])";
    auto before = transfers;
    CHECK(sdk.get_telematics_connections_v5() == 0 && transfers == before + 1 && !usedVerbose && detached());
    CHECK(captured.url == url + "&page=1&per_page=10" && captured.method == "GET" && captured.payload.empty());
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()[0]["extra"]["tags"].size() == 2 &&
          sdk.get_json_resp()[0]["extra"].isMember("value"));

    const char* filter = sdk.get_json_resp()[0]["connection_token"].asCString();
    response = R"([{"extension":"kept"},null,{"extension":"kept"}])";
    before = transfers;
    CHECK(sdk.get_telematics_connections_v5(5000000000LL, 100, filter) == 0 && transfers == before + 1 &&
          !usedVerbose && detached() && captured.method == "GET" && captured.payload.empty());
    CHECK(captured.url == url + "&connection_token=filter%20%2F%26%2B%3F&page=5000000000&per_page=100");
    const auto& reply = sdk.get_json_resp();
    CHECK(sdk.get_raw_resp() == response && reply.size() == 3 && reply[0]["extension"] == "kept" &&
          reply[1].isNull() && reply[2] == reply[0]);

    CRoute4Me noKey("");
    before = transfers;
    CHECK(noKey.get_telematics_connections_v5() == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_telematics_connections_v5(0, 10) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_telematics_connections_v5(1, 0) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_telematics_connections_v5(1, 101) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_telematics_connections_v5(1, 10, "") == CRoute4Me::ERR_PARAM && transfers == before);

    struct Failure { long http; const char* body; int error; };
    for (const auto& failure : {Failure{201, "[]", CRoute4Me::ERR_HTTP}, Failure{403, "{}", CRoute4Me::ERR_HTTP},
            Failure{200, "{}", CRoute4Me::ERR_JSON}, Failure{200, "[", CRoute4Me::ERR_JSON},
            Failure{200, R"({"errors":["denied"]})", CRoute4Me::ERR_API}}) {
        status = failure.http;
        response = failure.body;
        CHECK(sdk.get_telematics_connections_v5() == failure.error && !usedVerbose && detached());
    }
    status = 200;
    response = "[]";
    CHECK(sdk.get_telematics_connections_v5(1, 1) == 0 && captured.url == url + "&page=1&per_page=1" &&
          sdk.get_json_resp().isArray() && sdk.get_json_resp().empty() && !usedVerbose && detached());
    return true;
}

bool gatewayConnection()
{
    CRoute4Me sdk("constructor&key", true);
    const auto url = base + "/conn%2F%3F%20%26?api_token=api%20%26%2B";
    response = R"({"api_token":"api &+","connection_token":"conn/? &","extra":{"retained":true}})";
    auto before = transfers;
    CHECK(sdk.get_telematics_gateway_connection("api &+", "conn/? &") == 0 && transfers == before + 1);
    CHECK(captured.method == "GET" && captured.url == url && captured.payload.empty() && !usedVerbose && detached());
    CHECK((captured.headers == std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["extra"]["retained"] == true);

    const auto& saved = sdk.get_json_resp();
    response = "null";
    status = 202;
    before = transfers;
    CHECK(sdk.get_telematics_gateway_connection(saved["api_token"].asCString(), saved["connection_token"].asCString()) == 0 &&
          transfers == before + 1 && captured.url == url && !usedVerbose && detached());
    CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp() == response);

    before = transfers;
    for (const char* missing : {static_cast<const char*>(nullptr), ""})
        CHECK(sdk.get_telematics_gateway_connection(missing, "connection") == CRoute4Me::ERR_PARAM);
    for (const char* invalid : {static_cast<const char*>(nullptr), "", ".", ".."})
        CHECK(sdk.get_telematics_gateway_connection("api", invalid) == CRoute4Me::ERR_PARAM);
    CHECK(transfers == before && sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());

    struct Failure { long http; const char* body; int error; };
    for (const auto& failure : {Failure{403, "{}", CRoute4Me::ERR_HTTP}, Failure{302, "{}", CRoute4Me::ERR_HTTP},
            Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, R"({"errors":["denied"]})", CRoute4Me::ERR_API},
            Failure{200, "[]", CRoute4Me::ERR_JSON}, Failure{200, "true", CRoute4Me::ERR_JSON},
            Failure{200, "{", CRoute4Me::ERR_JSON}}) {
        status = 200;
        response = R"({"previous":true})";
        CHECK(sdk.get_telematics_gateway_connection("api", "connection") == 0);
        status = failure.http;
        response = failure.body;
        before = transfers;
        CHECK(sdk.get_telematics_gateway_connection("api", "connection") == failure.error &&
              transfers == before + 1 && !usedVerbose && detached());
        CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    }
    status = 200;
    response = "{}";
    CHECK(sdk.get_telematics_gateway_connection("api &+", "conn/? &") == 0 && sdk.get_json_resp().isObject() &&
          sdk.get_json_resp().empty() && captured.url == url && !usedVerbose && detached());
    CRoute4Me gatewayOnly("", true);
    CHECK(gatewayOnly.get_telematics_gateway_connection("api &+", "conn/? &") == 0 &&
          captured.url == url && !usedVerbose && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (int operation = 0; operation < 3; ++operation) {
        const std::string success = operation == 2 ? R"({"status":"OK","stale":true})" : "[]";
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{401, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "[] trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"status\":\"OK\",\"status\":\"failed\"}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API},
                Failure{200, "{}", CRoute4Me::ERR_JSON}, Failure{200, "null", CRoute4Me::ERR_JSON},
                Failure{200, operation == 2 ? "[]" : "{\"data\":[]}", CRoute4Me::ERR_JSON}}) {
            status = 200; response = success;
            CHECK(call(sdk, operation) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call(sdk, operation) == failure.error && transfers == before + 1 && detached());
            CHECK(sdk.get_raw_resp() == response && (!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("stale")));
        }
        status = 200; response = success;
        transferResult = CURLE_RECV_ERROR;
        CHECK(call(sdk, operation) == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK(call(sdk, operation) == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        CHECK(call(sdk, operation) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call(sdk, operation) == 0 && matches(operation));
    }
    for (const char* wrong : {R"({"status":false})", R"({"status":true})", R"({"status":null})", R"({"status":1})"}) {
        response = wrong;
        CHECK(call(sdk, 2) == CRoute4Me::ERR_JSON && sdk.get_json_resp().isMember("status"));
    }
    response = R"({"status":"ERROR","detail":"retained"})";
    CHECK(call(sdk, 2) == CRoute4Me::ERR_API && sdk.get_json_resp()["detail"] == "retained");
    response = R"({"status":"OK"})";
    CHECK(call(sdk, 2) == 0);
    status = 202; response.clear(); responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-ID: earlier-job\r\nLocation: /jobs/earlier\r\n\r\n";
    Json::Value ids(Json::arrayValue); ids.append(1);
    CHECK(sdk.remove_address_book_contacts_by_ids_v5(ids) == 0 && usedHeaderCallback && detached());
    status = 200; response = "[]";
    CHECK(call(sdk, 1) == 0 && matches(1) && sdk.get_json_resp().isArray());
    response = R"({"data":[],"current_page":1})";
    CHECK(sdk.get_telematics_errors("other-token", 1, 25) == 0 && !usedHeaderCallback && detached());
    CHECK(captured.url == "https://production-api-telematics.route4me.com/api/errors?api_token=other-token&limit=25&page=1");
    response = R"({"status":true})";
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/user.php?api_key=constructor%26key");
    response = "[]";
    CHECK(sdk.get_telematics_connections("v4-token") == 0 && captured.url == "https://api.route4me.com/api.v4/telematics/connections.php?api_token=v4-token");
    return call(sdk, 0) == 0 && matches(0);
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("constructor&key");
        passed = requests(sdk) && validation(sdk) && errorsAndReuse(sdk) && infoReads(sdk) &&
                 registerVendor(sdk) && v5Connections() && gatewayConnection();
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
