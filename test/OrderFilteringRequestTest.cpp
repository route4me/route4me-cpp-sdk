#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)

bool matches(const std::string& method, const std::string& path, const std::string& query,
             const Json::Value& body = Json::Value())
{
    CHECK(captured.method == method);
    CHECK(captured.url == "https://api.route4me.com/api.v4/" + path + "?api_key=key%26value" + query);
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(detached() && !usedHeaderCallback);
    if (body.isNull()) {
        CHECK(captured.payload.empty());
    } else {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        Json::Value decoded;
        std::string errors;
        std::istringstream input(captured.payload);
        CHECK(Json::parseFromStream(reader, input, &decoded, &errors) && decoded == body);
    }
    return true;
}

bool requests(CRoute4Me& sdk)
{
    Json::Value body(Json::objectValue);
    body["filter"]["query"] = "Caf\xc3\xa9 /&+";
    body["filter"]["display"] = "unrouted";
    body["filter"]["scheduled_for_YYMMDD"].append("2026-12-03");
    body["filter"]["scheduled_for_YYMMDD"].append("2026-12-04");
    body["filter"]["tracking_numbers"].append("repeat");
    body["filter"]["tracking_numbers"].append("repeat");
    body["filter"]["statuses"].append(1);
    body["filter"]["terms"]["custom_data.name"] = "value";
    body["filter"]["created_timestamp_start"] = Json::Int64(5000000000LL);
    body["filter"]["extension"] = Json::Value();
    body["api_key"] = "body-only";
    const auto originalBody = body;
    Json::Value options(Json::objectValue);
    options["limit"] = 10;
    options["offset"] = Json::UInt64(18446744073709551615ULL);
    options["extension"] = 1e20;
    options["label"] = "a /&+?";
    options["api_key"] = Json::Value(Json::arrayValue);
    const auto originalOptions = options;
    response = "{\"results\":[{\"order_id\":5000000000}],\"total\":123}";
    auto before = transfers;
    CHECK(sdk.filter_orders(body, options) == 0 && transfers == before + 1);
    CHECK(body == originalBody && options == originalOptions);
    CHECK(matches("POST", "order.php", "&extension=1e%2B20&label=a%20%2F%26%2B%3F&limit=10&offset=18446744073709551615", body));
    CHECK(sdk.get_json_resp()["results"][0]["order_id"].asInt64() == 5000000000LL);
    CHECK(sdk.get_json_resp()["total"] == 123 && sdk.get_raw_resp() == response);
    CHECK(sdk.filter_orders(body) == 0 && matches("POST", "order.php", "", body));
    Json::Value zero(Json::objectValue);
    zero["limit"] = 0;
    zero["offset"] = 0;
    CHECK(sdk.filter_orders(body, zero) == 0 && matches("POST", "order.php", "&limit=0&offset=0", body));

    Json::Value changes(Json::objectValue);
    changes["last_known_ts"] = Json::Int64(5000000000LL);
    changes["api_key"] = "ignored";
    const auto originalChanges = changes;
    response = "{\"fixture_change\":{\"id\":5000000000},\"extension\":null}";
    before = transfers;
    CHECK(sdk.get_order_updates(changes) == 0 && transfers == before + 1 && changes == originalChanges);
    CHECK(matches("GET", "orders/changes.php", "&last_known_ts=5000000000"));
    CHECK(sdk.get_json_resp()["fixture_change"]["id"].asInt64() == 5000000000LL);
    CHECK(sdk.get_json_resp().isMember("extension") && sdk.get_raw_resp() == response);
    CHECK(sdk.get_order_updates() == 0 && matches("GET", "orders/changes.php", ""));
    changes["last_known_ts"] = Json::UInt64(18446744073709551615ULL);
    CHECK(sdk.get_order_updates(changes) == 0 && matches("GET", "orders/changes.php", "&last_known_ts=18446744073709551615"));
    changes["last_known_ts"] = 0;
    CHECK(sdk.get_order_updates(changes) == 0 && matches("GET", "orders/changes.php", "&last_known_ts=0"));
    return true;
}

bool validation(CRoute4Me& sdk)
{
    Json::Value valid(Json::objectValue);
    valid["filter"] = Json::Value(Json::objectValue);
    const auto before = transfers;
    CHECK(sdk.filter_orders(Json::Value(Json::objectValue)) == CRoute4Me::ERR_PARAM_TP);
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value("text"), Json::Value(true), Json::Value(Json::arrayValue)}) {
        CHECK(sdk.filter_orders(bad) == CRoute4Me::ERR_PARAM_TP);
        Json::Value badFilter(Json::objectValue);
        badFilter["filter"] = bad;
        CHECK(sdk.filter_orders(badFilter) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.filter_orders(valid, bad) == CRoute4Me::ERR_SYNTAX);
        CHECK(sdk.get_order_updates(bad) == CRoute4Me::ERR_SYNTAX);
    }
    for (const auto& bad : {Json::Value(), Json::Value("10"), Json::Value(true), Json::Value(-1), Json::Value(1.0), Json::Value(1.5), Json::Value(Json::arrayValue)}) {
        for (const char* name : {"limit", "offset"}) {
            Json::Value options(Json::objectValue);
            options[name] = bad;
            CHECK(sdk.filter_orders(valid, options) == CRoute4Me::ERR_PARAM_TP);
        }
        if (bad.type() != Json::intValue && bad.type() != Json::uintValue) {
            Json::Value options(Json::objectValue);
            options["last_known_ts"] = bad;
            CHECK(sdk.get_order_updates(options) == CRoute4Me::ERR_PARAM_TP);
        }
    }
    for (const auto& bad : {Json::Value(), Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
        Json::Value options(Json::objectValue);
        options["extension"] = bad;
        CHECK(sdk.filter_orders(valid, options) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.get_order_updates(options) == CRoute4Me::ERR_PARAM_TP);
    }
    CRoute4Me badKey("escape-failure");
    CHECK(badKey.filter_orders(valid) == CRoute4Me::ERR_CURL);
    CHECK(badKey.get_order_updates() == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    Json::Value body(Json::objectValue);
    body["filter"] = Json::Value(Json::objectValue);
    for (int operation = 0; operation < 2; ++operation) {
        auto call = [&] { return operation == 0 ? sdk.filter_orders(body) : sdk.get_order_updates(); };
        response = "{\"old\":true}";
        status = 200;
        CHECK(call() == 0);
        for (long code : {302L, 400L, 503L}) {
            status = code;
            CHECK(call() == CRoute4Me::ERR_HTTP && sdk.get_json_resp().isNull() && detached());
        }
        status = 200;
        for (const char* invalid : {"not JSON", "{} trailing", "{\"results\":[],\"results\":{}}"}) {
            response = invalid;
            CHECK(call() == CRoute4Me::ERR_JSON && sdk.get_json_resp().isNull() && detached());
        }
        for (long code : {200L, 202L, 204L}) {
            status = code;
            response.clear();
            CHECK(call() == CRoute4Me::ERR_CURL_EMPTY && sdk.get_json_resp().isNull());
        }
        status = 200;
        response = "{\"errors\":[\"denied\"]}";
        CHECK(call() == CRoute4Me::ERR_API && sdk.get_json_resp()["errors"][0] == "denied");
        response = "{\"results\":[]}";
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
        CHECK(call() == 0 && sdk.get_json_resp()["results"].isArray());
    }
    // The new read-only filter requires a filter object; legacy add_order stays unchanged.
    Json::Value order(Json::objectValue);
    order["address_alias"] = "legacy";
    status = 503;
    response = "{\"legacy\":true}";
    CHECK(sdk.add_order(order) == 0 && sdk.get_json_resp()["legacy"] == true);
    CHECK(captured.method == "POST" && captured.headers.empty() && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/order.php?api_key=key%26value");
    status = 200;
    response = "{\"data\":[]}";
    CHECK(sdk.get_order_platform_custom_fields() == 0);
    CHECK(captured.method == "GET" && captured.payload.empty() && detached());
    CHECK(captured.url == "https://wh.route4me.com/modules/api/v5.0/orders-platform/order-custom-user-fields?api_key=key%26value");
    CHECK(sdk.get_order_updates() == 0 && matches("GET", "orders/changes.php", ""));
    return true;
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk) && validation(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
