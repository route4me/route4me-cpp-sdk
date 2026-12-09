#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/orders-platform/";

Json::Value ids()
{
    Json::Value value(Json::arrayValue);
    value.append("001a");
    value.append("002b");
    return value;
}

Json::Value orders()
{
    Json::Value value(Json::arrayValue), order(Json::objectValue);
    order["address_alias"] = "Depot";
    value.append(order);
    return value;
}

Json::Value selection()
{
    Json::Value value(Json::objectValue);
    value["data"]["is_pending"] = false;
    value["filters"]["order_ids"] = ids();
    return value;
}

int call(CRoute4Me& sdk, int operation)
{
    if (operation == 0) return sdk.batch_create_orders_v5(orders());
    if (operation == 1) return sdk.batch_delete_orders_v5(ids());
    if (operation == 2) return sdk.batch_update_orders_v5(ids(), Json::Value(Json::objectValue));
    return sdk.batch_update_orders_by_filters_v5(selection());
}

bool matches(const char* method, const char* path, const Json::Value& expected)
{
    CHECK(captured.method == method && captured.url == base + path + "?api_key=key%26value");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value decoded;
    std::string errors;
    std::istringstream input(captured.payload);
    CHECK(Json::parseFromStream(reader, input, &decoded, &errors) && decoded == expected);
    return true;
}

bool requests(CRoute4Me& sdk)
{
    auto values = orders();
    values[0]["address_alias"] = "Depot /&+? caf\xc3\xa9";
    values[0]["is_pending"] = false;
    values[0]["member_id"] = Json::Int64(5000000000LL);
    values[0]["extension"]["wide"] = Json::UInt64(18446744073709551615ULL);
    values[0]["extension"]["null"] = Json::Value();
    values[0]["api_key"] = "body-only";
    const auto copy = values[0];
    values.append(copy);
    const auto original = values;
    Json::Value expected(Json::objectValue);
    expected["data"] = values;
    response = "{\"status\":true,\"async\":true,\"extension\":null}";
    auto before = transfers;
    CHECK(sdk.batch_create_orders_v5(values) == 0 && values == original && transfers == before + 1);
    CHECK(matches("POST", "batch-create", expected) && sdk.get_raw_resp() == response);
    CHECK(sdk.get_json_resp()["async"] == true && sdk.get_json_resp().isMember("extension"));

    auto orderIds = ids();
    orderIds.append("001a");
    orderIds.append("id /&+? caf\xc3\xa9");
    orderIds.append(std::string("\0tail", 5));
    orderIds.append(std::string(1, '\0'));
    const auto originalIds = orderIds;
    expected = Json::Value(Json::objectValue);
    expected["order_ids"] = orderIds;
    response = "{\"status\":true}";
    CHECK(sdk.batch_delete_orders_v5(orderIds) == 0 && orderIds == originalIds);
    CHECK(matches("POST", "batch-delete", expected));
    const auto changes = values[0];
    expected["data"] = changes;
    response = "[{\"order_id\":\"001a\",\"extension\":null},{\"order_id\":\"002b\"}]";
    CHECK(sdk.batch_update_orders_v5(orderIds, changes) == 0 && orderIds == originalIds && changes == values[0]);
    CHECK(matches("POST", "batch-update", expected) && sdk.get_json_resp().isArray());
    CHECK(sdk.get_json_resp().size() == 2 && sdk.get_raw_resp() == response);
    response = "[]";
    CHECK(sdk.batch_update_orders_v5(orderIds, changes) == 0 && sdk.get_json_resp().empty());

    auto filtered = selection();
    filtered["data"] = changes;
    filtered["search"]["query"] = "selected /&+? caf\xc3\xa9";
    filtered["search"]["matches"]["address_alias"] = "Depot";
    filtered["filters"]["excluded_ids"].append("000c");
    filtered["filters"]["only_geocoded"] = false;
    filtered["filters"]["updated_timestamp"] = Json::UInt64(18446744073709551615ULL);
    filtered["extension"] = Json::Value();
    const auto originalFiltered = filtered;
    for (const char* reply : {"{\"status\":true,\"async\":true}", "{\"status\":true,\"async\":false}",
                             "{\"success\":1}", "{\"success\":true,\"async\":true}",
                             "{\"status\":true,\"success\":1,\"extension\":null}"}) {
        response = reply;
        before = transfers;
        CHECK(sdk.batch_update_orders_by_filters_v5(filtered) == 0 && filtered == originalFiltered);
        CHECK(transfers == before + 1 && matches("PUT", "batch-update/filter", originalFiltered));
        CHECK(sdk.get_raw_resp() == reply);
    }
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"), Json::Value(Json::objectValue)}) {
        CHECK(sdk.batch_create_orders_v5(bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.batch_delete_orders_v5(bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.batch_update_orders_v5(bad, Json::Value(Json::objectValue)) == CRoute4Me::ERR_PARAM_TP);
    }
    const Json::Value empty(Json::arrayValue);
    CHECK(sdk.batch_create_orders_v5(empty) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.batch_delete_orders_v5(empty) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.batch_update_orders_v5(empty, Json::Value(Json::objectValue)) == CRoute4Me::ERR_PARAM);
    auto badOrders = orders();
    badOrders.append("not an order");
    CHECK(sdk.batch_create_orders_v5(badOrders) == CRoute4Me::ERR_PARAM_TP);
    for (const auto& bad : {Json::Value(), Json::Value(""), Json::Value(1), Json::Value(1.0), Json::Value(true), Json::Value(Json::objectValue)}) {
        auto badIds = ids();
        badIds.append(bad);
        CHECK(sdk.batch_delete_orders_v5(badIds) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.batch_update_orders_v5(badIds, Json::Value(Json::objectValue)) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"), Json::Value(Json::arrayValue)}) {
        CHECK(sdk.batch_update_orders_v5(ids(), bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.batch_update_orders_by_filters_v5(bad) == CRoute4Me::ERR_PARAM_TP);
        auto filter = selection();
        filter["data"] = bad;
        CHECK(sdk.batch_update_orders_by_filters_v5(filter) == CRoute4Me::ERR_PARAM_TP);
        for (const char* name : {"filters", "search"}) {
            filter = selection();
            filter[name] = bad;
            CHECK(sdk.batch_update_orders_by_filters_v5(filter) == CRoute4Me::ERR_PARAM_TP);
        }
    }
    Json::Value missing(Json::objectValue);
    CHECK(sdk.batch_update_orders_by_filters_v5(missing) == CRoute4Me::ERR_PARAM_TP);
    missing["data"] = Json::Value(Json::objectValue);
    CHECK(sdk.batch_update_orders_by_filters_v5(missing) == CRoute4Me::ERR_PARAM);
    CRoute4Me badKey("escape-failure");
    for (int operation = 0; operation < 4; ++operation) CHECK(call(badKey, operation) == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    return true;
}

bool responseFlags(CRoute4Me& sdk)
{
    for (int operation : {0, 1, 3}) {
        for (const char* bad : {"{}", "[]", "{\"status\":1}", "{\"status\":\"true\"}",
                                "{\"status\":null}", "{\"status\":true,\"async\":1}"}) {
            response = bad;
            CHECK(call(sdk, operation) == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response);
        }
        response = "{\"status\":false,\"async\":true,\"message\":\"denied\"}";
        CHECK(call(sdk, operation) == CRoute4Me::ERR_API && sdk.get_json_resp()["message"] == "denied");
    }
    for (const char* failed : {"{\"success\":false}", "{\"success\":0,\"async\":true}",
                              "{\"status\":true,\"success\":0}", "{\"status\":false,\"success\":1}"}) {
        response = failed;
        CHECK(call(sdk, 3) == CRoute4Me::ERR_API && sdk.get_raw_resp() == response);
    }
    for (const char* bad : {"{\"success\":null}", "{\"success\":\"1\"}", "{\"success\":1.0}",
                          "{\"success\":2}", "{\"success\":-1}", "{\"success\":18446744073709551615}"}) {
        response = bad;
        CHECK(call(sdk, 3) == CRoute4Me::ERR_JSON);
    }
    response = "{\"success\":1}";
    CHECK(call(sdk, 0) == CRoute4Me::ERR_JSON && call(sdk, 1) == CRoute4Me::ERR_JSON);
    response = "{\"status\":true}";
    CHECK(call(sdk, 2) == CRoute4Me::ERR_JSON);
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (int operation = 0; operation < 4; ++operation) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{403, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "not JSON", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"status\":true,\"status\":false}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = operation == 2 ? "[{\"stale\":true}]" : "{\"stale\":true,\"status\":true}";
            CHECK(call(sdk, operation) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call(sdk, operation) == failure.error && transfers == before + 1 && detached());
            CHECK(sdk.get_json_resp().isNull() || sdk.get_json_resp().isMember("errors"));
            CHECK(sdk.get_raw_resp() == response);
        }
        status = 200; response = operation == 2 ? "[]" : "{\"status\":true}";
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
        CHECK(call(sdk, operation) == 0 && detached());
    }
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids()) == 0 && usedHeaderCallback);
    status = 200; response = "{\"status\":true,\"async\":true}";
    CHECK(call(sdk, 0) == 0 && !usedHeaderCallback && !sdk.get_json_resp().isMember("jobId"));
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_vehicles(2, 10) == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    responseHeaders.clear(); status = 200; response = "{\"status\":true}";
    return call(sdk, 1) == 0 && detached();
}

bool responseBackedInputs(CRoute4Me& sdk)
{
    const auto source = orders();
    Json::Value expected(Json::objectValue);
    expected["data"] = source;
    for (bool child : {false, true}) {
        // Seed both a root array and an array nested in the SDK's previous reply.
        response = child ? Json::FastWriter().write(expected) : Json::FastWriter().write(source);
        CHECK(sdk.get_device_tracking_history_v5("fixture") == 0);
        const auto& borrowed = child ? sdk.get_json_resp()["data"] : sdk.get_json_resp();
        response = "{\"status\":true,\"async\":true}";
        const auto before = transfers;
        CHECK(sdk.batch_create_orders_v5(borrowed) == 0 && transfers == before + 1);
        CHECK(matches("POST", "batch-create", expected));
    }

    // An invalid borrowed batch must leave the previous response intact.
    response = "{\"data\":[],\"kept\":true}";
    CHECK(sdk.get_device_tracking_history_v5("fixture") == 0);
    const auto previous = sdk.get_json_resp();
    auto before = transfers;
    CHECK(sdk.batch_create_orders_v5(sdk.get_json_resp()["data"]) == CRoute4Me::ERR_PARAM);
    CHECK(transfers == before && sdk.get_json_resp() == previous && sdk.get_raw_resp() == response);

    response = Json::FastWriter().write(source);
    CHECK(sdk.get_device_tracking_history_v5("fixture") == 0);
    transferResult = CURLE_RECV_ERROR;
    before = transfers;
    CHECK(sdk.batch_create_orders_v5(sdk.get_json_resp()) == CRoute4Me::ERR_CURL_RESP);
    CHECK(transfers == before + 1 && sdk.get_json_resp().isNull() && detached());
    CHECK(matches("POST", "batch-create", expected));
    transferResult = CURLE_OK;
    response = "{\"status\":true}";
    CHECK(sdk.batch_create_orders_v5(source) == 0 && matches("POST", "batch-create", expected));

    Json::Value deletion(Json::objectValue);
    deletion["order_ids"] = ids();
    response = Json::FastWriter().write(deletion["order_ids"]);
    CHECK(sdk.get_device_tracking_history_v5("fixture") == 0);
    response = "{\"status\":true}";
    CHECK(sdk.batch_delete_orders_v5(sdk.get_json_resp()) == 0 && matches("POST", "batch-delete", deletion));

    Json::Value update(deletion);
    update["data"]["is_pending"] = false;
    response = Json::FastWriter().write(update);
    CHECK(sdk.get_device_tracking_history_v5("fixture") == 0);
    response = "[]";
    CHECK(sdk.batch_update_orders_v5(sdk.get_json_resp()["order_ids"], sdk.get_json_resp()["data"]) == 0);
    CHECK(matches("POST", "batch-update", update));

    // Filtered updates still need the copying helper: their body may be the reply itself.
    const auto filtered = selection();
    response = Json::FastWriter().write(filtered);
    CHECK(sdk.get_device_tracking_history_v5("fixture") == 0);
    response = "{\"status\":true}";
    CHECK(sdk.batch_update_orders_by_filters_v5(sdk.get_json_resp()) == 0);
    return matches("PUT", "batch-update/filter", filtered);
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk) && validation(sdk) && responseFlags(sdk) && errorsAndReuse(sdk) && responseBackedInputs(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
