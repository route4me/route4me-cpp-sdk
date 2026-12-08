#include "SimulatedCurl.h"
#include <iostream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)

bool matches(const std::string& method, const std::string& path, const std::string& query)
{
    CHECK(captured.method == method);
    CHECK(captured.url == "https://api.route4me.com/" + path + "?address_id=00042%20%2F%26%2B&api_key=key%26value&" + query + "&route_id=route%20%2F%26%2B%C3%A9");
    CHECK(captured.payload.empty());
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    return true;
}

bool requests(CRoute4Me& sdk)
{
    const char* route = "route /&+\xc3\xa9";
    const char* address = "00042 /&+";
    response = "{\"status\":true,\"count\":5000000000,\"extension\":null}";
    auto before = transfers;
    CHECK(sdk.mark_address_visited_action(route, address, true, Json::Int64(5000000000LL)) == 0 && transfers == before + 1);
    CHECK(matches("PUT", "actions/address/update_address_visited.php", "is_visited=1&member_id=5000000000"));
    CHECK(sdk.get_json_resp()["count"].asInt64() == 5000000000LL && sdk.get_json_resp().isMember("extension"));
    CHECK(sdk.get_raw_resp() == response);
    CHECK(sdk.mark_address_visited_action(route, address, false, Json::Int64(9223372036854775807LL)) == 0);
    CHECK(matches("PUT", "actions/address/update_address_visited.php", "is_visited=0&member_id=9223372036854775807"));

    before = transfers;
    CHECK(sdk.mark_address_departed_get(route, address, true) == 0 && transfers == before + 1);
    CHECK(matches("GET", "api/route/mark_address_departed.php", "is_departed=1"));
    CHECK(sdk.mark_address_departed_get(route, address, false, Json::Int64(5000000000LL)) == 0);
    CHECK(matches("GET", "api/route/mark_address_departed.php", "is_departed=0&member_id=5000000000"));
    CHECK(sdk.mark_address_departed_get(route, address, false, 0) == 0);
    CHECK(matches("GET", "api/route/mark_address_departed.php", "is_departed=0&member_id=0"));
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (const char* bad : {static_cast<const char*>(nullptr), ""}) {
        CHECK(sdk.mark_address_visited_action(bad, "address", true, 1) == CRoute4Me::ERR_PARAM);
        CHECK(sdk.mark_address_visited_action("route", bad, true, 1) == CRoute4Me::ERR_PARAM);
        CHECK(sdk.mark_address_departed_get(bad, "address", true) == CRoute4Me::ERR_PARAM);
        CHECK(sdk.mark_address_departed_get("route", bad, true) == CRoute4Me::ERR_PARAM);
        CHECK(sdk.mark_address_departed_get(bad, "address", true, 1) == CRoute4Me::ERR_PARAM);
        CHECK(sdk.mark_address_departed_get("route", bad, true, 1) == CRoute4Me::ERR_PARAM);
        CHECK(sdk.mark_address_visited_get(bad, "address", true) == CRoute4Me::ERR_PARAM);
        CHECK(sdk.mark_address_visited_get("route", bad, true, 1) == CRoute4Me::ERR_PARAM);
    }
    CHECK(sdk.mark_address_visited_action("escape-failure", "address", true, 1) == CRoute4Me::ERR_CURL);
    CHECK(sdk.mark_address_visited_action("route", "escape-failure", true, 1) == CRoute4Me::ERR_CURL);
    CHECK(sdk.mark_address_departed_get("escape-failure", "address", true) == CRoute4Me::ERR_CURL);
    CHECK(sdk.mark_address_departed_get("route", "escape-failure", true, 1) == CRoute4Me::ERR_CURL);
    CHECK(sdk.mark_address_visited_get("escape-failure", "address", true) == CRoute4Me::ERR_CURL);
    CHECK(sdk.mark_address_visited_get("route", "escape-failure", true, 1) == CRoute4Me::ERR_CURL);
    CRoute4Me badKey("escape-failure");
    CHECK(badKey.mark_address_visited_action("route", "address", true, 1) == CRoute4Me::ERR_CURL);
    CHECK(badKey.mark_address_departed_get("route", "address", true) == CRoute4Me::ERR_CURL);
    CHECK(badKey.mark_address_visited_get("route", "address", true, 1) == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    return true;
}

bool routeVisitedPut(CRoute4Me& sdk)
{
    const char* route = "route /&+\xc3\xa9";
    const char* address = "00042 /&+";
    const std::string base = "https://www.route4me.com/api/route/mark_address_visited.php"
        "?address_id=00042%20%2F%26%2B&api_key=key%26value&format=json&is_visited=1";
    const std::string routeParam = "&route_id=route%20%2F%26%2B%C3%A9";
    auto call = [&] { return sdk.mark_address_visited_put(route, address); };
    status = 200;
    response = R"({"status":true,"detail":{"retained":true},"extension":null})";
    const auto before = transfers;
    CHECK(call() == 0 && captured.url == base + routeParam);
    CHECK(captured.method == "PUT" && captured.payload == "{}\n");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedVerbose && !usedMime && !usedHeaderCallback && detached());
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["detail"]["retained"] == true);
    CHECK(sdk.get_json_resp().isMember("extension"));
    CHECK(sdk.mark_address_visited_put(route, address, 0) == 0 && captured.url == base + routeParam);
    CHECK(sdk.mark_address_visited_put(route, address, Json::Int64(9223372036854775807LL)) == 0);
    CHECK(captured.url == base + "&member_id=9223372036854775807" + routeParam && transfers == before + 3);

    const auto beforeInvalid = transfers;
    for (const char* bad : {static_cast<const char*>(nullptr), ""}) {
        CHECK(sdk.mark_address_visited_put(bad, address) == CRoute4Me::ERR_PARAM);
        CHECK(sdk.mark_address_visited_put(route, bad) == CRoute4Me::ERR_PARAM);
    }
    CHECK(sdk.mark_address_visited_put(route, address, -1) == CRoute4Me::ERR_PARAM);
    CHECK(transfers == beforeInvalid && detached());

    for (long code : {201L, 204L, 307L, 403L}) {
        status = code;
        const auto beforeFailure = transfers;
        CHECK(call() == CRoute4Me::ERR_HTTP && transfers == beforeFailure + 1);
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp().isNull() && !usedVerbose && detached());
    }
    status = 200;
    for (const char* invalid : {"{}", "[]", R"({"status":1})", R"({"status":"true"})",
                                R"({"status":true,"status":false})", "{} trailing"}) {
        response = invalid;
        CHECK(call() == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response && detached());
    }
    response = R"({"status":false,"detail":"retained"})";
    CHECK(call() == CRoute4Me::ERR_API && sdk.get_raw_resp() == response);
    CHECK(sdk.get_json_resp()["status"] == false && sdk.get_json_resp()["detail"] == "retained");
    response = R"({"errors":["denied"]})";
    CHECK(call() == CRoute4Me::ERR_API && sdk.get_json_resp()["errors"][0] == "denied");

    // Reusing this verbose client still exercises the established GET count contract.
    response = "1";
    CHECK(sdk.mark_address_visited_get(route, address, false) == 0 && sdk.get_json_resp() == 1);
    CHECK(matches("GET", "actions/address/update_address_visited.php", "is_visited=0") && usedVerbose);
    response = R"({"status":true})";
    CHECK(call() == 0 && !usedVerbose && sdk.get_json_resp()["status"] == true && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (int operation = 0; operation < 3; ++operation) {
        auto call = [&] {
            if (operation == 0) return sdk.mark_address_visited_action("route", "address", true, 1);
            if (operation == 1) return sdk.mark_address_departed_get("route", "address", true);
            return sdk.mark_address_departed_get("route", "address", true, Json::Int64(5000000000LL));
        };
        status = 200;
        response = "{\"status\":true,\"old\":true}";
        CHECK(call() == 0);
        responseHeaders = "HTTP/1.1 303 See Other\r\nLocation: https://example.invalid/redirect\r\n\r\n";
        for (long code : {302L, 303L, 403L, 503L}) {
            status = code;
            const auto before = transfers;
            CHECK(call() == CRoute4Me::ERR_HTTP && transfers == before + 1);
            CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp() == response && detached());
        }
        responseHeaders.clear();
        status = 200;
        for (const char* invalid : {"not JSON", "{} trailing", "{\"status\":true,\"status\":false}", "1", "\"1\"", "true", "null"}) {
            response = invalid;
            CHECK(call() == CRoute4Me::ERR_JSON && sdk.get_json_resp().isNull() && detached());
        }
        for (const char* invalid : {"{}", "[]", "{\"status\":null}", "{\"status\":1}", "{\"status\":\"true\"}"}) {
            response = invalid;
            CHECK(call() == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response && detached());
        }
        response = "{}";
        CHECK(call() == CRoute4Me::ERR_JSON && !sdk.get_json_resp().isMember("status"));
        response = "{\"status\":false,\"error\":\"not updated\"}";
        CHECK(call() == CRoute4Me::ERR_API && sdk.get_json_resp()["status"] == false);
        CHECK(sdk.get_json_resp()["error"] == "not updated" && sdk.get_raw_resp() == response);
        response = "{\"status\":true,\"errors\":[\"denied\"]}";
        CHECK(call() == CRoute4Me::ERR_API && sdk.get_json_resp()["errors"][0] == "denied");
        response.clear();
        for (long code : {200L, 202L, 204L}) {
            status = code;
            CHECK(call() == CRoute4Me::ERR_CURL_EMPTY && sdk.get_json_resp().isNull());
        }
        status = 200;
        response = "{\"status\":true}";
        transferResult = CURLE_RECV_ERROR;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull() && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull() && detached());
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call() == 0 && sdk.get_json_resp()["status"] == true);
    }
    // Existing PUT endpoints keep their original paths, headers and response policy.
    status = 503;
    response = "{\"status\":false,\"legacy\":true}";
    CHECK(sdk.mark_address_visited("route", "address", false, 7) == 0);
    CHECK(captured.url == "https://api.route4me.com/api/address/update_address_visited.php?address_id=address&api_key=key%26value&is_visited=0&member_id=7&route_id=route");
    CHECK(captured.method == "PUT" && captured.headers.empty() && captured.payload.empty() && detached());
    CHECK(sdk.mark_address_departed("route", "address", true, 7) == 0);
    CHECK(captured.url == "https://api.route4me.com/api/route/mark_address_departed.php?address_id=address&api_key=key%26value&is_departed=1&member_id=7&route_id=route");
    CHECK(captured.method == "PUT" && captured.headers.empty() && sdk.get_json_resp()["legacy"] == true);
    status = 200;
    response = "[]";
    CHECK(sdk.get_address_book_depots_v5() == 0 && sdk.get_json_resp().isArray());
    CHECK(captured.method == "GET" && captured.payload.empty() && !usedHeaderCallback && detached());
    response = "{\"status\":true}";
    CHECK(sdk.mark_address_departed_get("route", "address", false) == 0 && sdk.get_json_resp()["status"] == true);
    return true;
}

bool integerResponses(CRoute4Me& sdk)
{
    const char* route = "route /&+\xc3\xa9";
    const char* address = "00042 /&+";
    response = "1"; // The official cURL GET visited response fixture is bare integer 1.
    auto before = transfers;
    CHECK(sdk.mark_address_visited_get(route, address, true) == 0 && transfers == before + 1);
    CHECK(matches("GET", "actions/address/update_address_visited.php", "is_visited=1"));
    CHECK(sdk.get_json_resp().type() == Json::intValue && sdk.get_json_resp() == 1 && sdk.get_raw_resp() == "1");
    response = "18446744073709551615";
    CHECK(sdk.mark_address_visited_get(route, address, false, Json::Int64(9223372036854775807LL)) == 0);
    CHECK(matches("GET", "actions/address/update_address_visited.php", "is_visited=0&member_id=9223372036854775807"));
    CHECK(sdk.get_json_resp().asUInt64() == Json::UInt64(18446744073709551615ULL));
    for (int operation = 0; operation < 2; ++operation) {
        auto call = [&] { return operation == 0 ? sdk.mark_address_visited_get("route", "address", true) :
                            sdk.mark_address_visited_get("route", "address", false, Json::Int64(5000000000LL)); };
        for (const char* invalid : {"-1", "1.0", "true", "null", "\"1\"", "[]", "{}", "{\"status\":true}"}) {
            response = invalid;
            CHECK(call() == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response && detached());
        }
        response = "0";
        CHECK(call() == 0 && sdk.get_json_resp() == 0 && sdk.get_raw_resp() == "0");
        response = "{\"errors\":[\"denied\"]}";
        CHECK(call() == CRoute4Me::ERR_API && sdk.get_json_resp()["errors"][0] == "denied");
        for (const char* invalid : {"1 trailing", "1 2", "{\"status\":true,\"status\":false}", "not JSON"}) {
            response = invalid;
            CHECK(call() == CRoute4Me::ERR_JSON && sdk.get_json_resp().isNull() && detached());
        }
        response = "1";
        for (long code : {302L, 303L, 403L, 503L}) {
            status = code;
            before = transfers;
            CHECK(call() == CRoute4Me::ERR_HTTP && transfers == before + 1 && sdk.get_json_resp().isNull());
        }
        response.clear();
        for (long code : {200L, 202L, 204L}) {
            status = code;
            CHECK(call() == CRoute4Me::ERR_CURL_EMPTY && sdk.get_json_resp().isNull());
        }
        status = 200;
        response = "1";
        transferResult = CURLE_RECV_ERROR;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull() && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull() && detached());
        failInfo = false;
        failSetopt = true;
        before = transfers;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call() == 0 && sdk.get_json_resp() == 1);
    }
    // Scalar acceptance is scoped to this one response contract.
    CHECK(sdk.mark_address_visited_action("route", "address", true, 1) == CRoute4Me::ERR_JSON);
    CHECK(sdk.mark_address_departed_get("route", "address", true) == CRoute4Me::ERR_JSON);
    CHECK(sdk.get_address_book_depots_v5() == CRoute4Me::ERR_JSON && sdk.get_json_resp().isNull());
    response = "{\"status\":true}";
    CHECK(sdk.mark_address_departed_get("route", "address", true) == 0);
    response = "1";
    CHECK(sdk.mark_address_visited_get("route", "address", true) == 0 && detached());
    return true;
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk) && validation(sdk) && errorsAndReuse(sdk) && integerResponses(sdk);
        CRoute4Me verbose("key&value", true);
        passed = passed && routeVisitedPut(verbose);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
