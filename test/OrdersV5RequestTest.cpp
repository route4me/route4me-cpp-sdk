#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
const std::string base = "https://wh.route4me.com/modules/api/v5.0/";
const std::string fields = "orders-platform/order-custom-user-fields";

#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)

bool matches(const std::string& method, const std::string& path,
             const Json::Value& body = Json::Value(), const std::string& query = "")
{
    CHECK(captured.method == method);
    CHECK(captured.url == base + path + "?api_key=key%26value" + query);
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(detached());
    if (body.isNull()) {
        CHECK(captured.payload.empty());
    } else {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        Json::Value decoded;
        std::string errors;
        std::istringstream input(captured.payload);
        CHECK(Json::parseFromStream(reader, input, &decoded, &errors));
        CHECK(decoded == body);
    }
    return true;
}

bool requests(CRoute4Me& sdk)
{
    Json::Value archive(Json::objectValue);
    archive["cursor"] = "page /&+";
    archive["per_page"] = 10;
    archive["filters"]["scheduled_for"] = "2026-12-03";
    archive["extension"] = Json::Value();
    const auto originalArchive = archive;
    response = "{\"data\":[{\"order_id\":5000000000}],\"next_page_cursor\":\"next\"}";
    auto before = transfers;
    CHECK(sdk.get_archived_orders_v5(archive) == 0 && transfers == before + 1);
    CHECK(archive == originalArchive && matches("POST", "orders/archive", originalArchive));
    CHECK(sdk.get_json_resp()["data"][0]["order_id"].asInt64() == 5000000000LL);
    CHECK(sdk.get_json_resp()["next_page_cursor"] == "next" && sdk.get_raw_resp() == response);

    Json::Value search(Json::objectValue);
    search["offset"] = Json::UInt64(18446744073709551615ULL);
    search["limit"] = 3;
    search["order_ids"].append("same");
    search["order_ids"].append("same");
    search["fields"].append("order_uuid");
    search["orderBy"]["created_timestamp"] = "desc";
    search["filters"]["display"] = "unrouted";
    search["extension"]["empty"] = "";
    search["extension"]["enabled"] = false;
    search["extension"]["null"] = Json::Value();
    search["api_key"] = "body-only";
    const auto originalSearch = search;
    response = "{\"data\":[],\"total\":100}";
    before = transfers;
    CHECK(sdk.search_orders_platform(search) == 0 && transfers == before + 1);
    CHECK(search == originalSearch && matches("POST", "orders-platform", originalSearch));
    CHECK(sdk.get_json_resp()["total"] == 100); // No automatic page or archive traversal.

    Json::Value groups(Json::objectValue);
    groups["filters"]["scheduled_for_range"].append("2026-12-03");
    groups["filters"]["scheduled_for_range"].append("2026-12-04");
    groups["filters"]["statuses"].append("fixture-status");
    groups["filters"]["statuses"].append("fixture-status");
    groups["extension"]["wide"] = Json::UInt64(18446744073709551615ULL);
    const auto originalGroups = groups;
    response = "{\"data\":{\"items\":[{\"group_id\":\"fixture-group\"}]}}";
    before = transfers;
    CHECK(sdk.get_order_groups_v5(groups) == 0 && transfers == before + 1 && groups == originalGroups);
    CHECK(matches("POST", "orders/aggregation/combined", originalGroups));
    CHECK(sdk.get_json_resp()["data"]["items"][0]["group_id"] == "fixture-group");

    Json::Value assignment(Json::objectValue);
    assignment["optimization_profile_id"] = "profile+1";
    assignment["group_id"] = "group/alpha";
    before = transfers;
    CHECK(sdk.assign_optimization_profile_to_order_group_v5("", "group/alpha") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.assign_optimization_profile_to_order_group_v5("profile+1", "") == CRoute4Me::ERR_PARAM);
    CHECK(transfers == before);
    response = R"({"data":{"assigned":true}})";
    CHECK(sdk.assign_optimization_profile_to_order_group_v5("profile+1", "group/alpha") == 0);
    CHECK(matches("POST", "orders/aggregation/assign-optimization-profile", assignment));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp().isNull() && transfers == before + 1);
    status = 403;
    CHECK(sdk.assign_optimization_profile_to_order_group_v5("profile+1", "group/alpha") == CRoute4Me::ERR_HTTP);
    CHECK(detached() && transfers == before + 2);
    status = 200;
    response = "fixture text reply";
    CHECK(sdk.assign_optimization_profile_to_order_group_v5("profile+1", "group/alpha") == 0);
    CHECK(sdk.get_raw_resp() == response && detached() && transfers == before + 3);

    Json::Value field(Json::objectValue);
    field["order_custom_field_name"] = "field /&+";
    field["order_custom_field_label"] = "Caf\xc3\xa9";
    field["order_custom_field_type"] = "dropdown";
    field["order_custom_field_type_info"]["allowed_values"].append("first");
    field["order_custom_field_type_info"]["allowed_values"].append("first");
    field["extension"] = Json::Value();
    const auto originalField = field;
    response = "{\"data\":{\"order_custom_field_uuid\":\"uuid\"}}";
    for (int repeat = 0; repeat < 2; ++repeat) {
        CHECK(sdk.create_order_platform_custom_field(field) == 0 && matches("POST", fields, originalField));
        CHECK(sdk.update_order_platform_custom_field("id /&+?#", field) == 0 &&
              matches("PUT", fields + "/id%20%2F%26%2B%3F%23", originalField));
        CHECK(field == originalField);
        CHECK(sdk.delete_order_platform_custom_field("id /&+?#") == 0 &&
              matches("DELETE", fields + "/id%20%2F%26%2B%3F%23"));
        CHECK(sdk.get_order_platform_custom_fields() == 0 && matches("GET", fields));
        CHECK(sdk.get_order_custom_fields_v5() == 0 && matches("GET", "order-custom-user-fields"));
    }
    CHECK(sdk.update_order_platform_custom_field(".", field) == 0 && matches("PUT", fields + "/%2E", field));
    CHECK(sdk.delete_order_platform_custom_field("..") == 0 && matches("DELETE", fields + "/%2E%2E"));
    CHECK(sdk.delete_order_platform_custom_field("caf\xc3\xa9") == 0 && matches("DELETE", fields + "/caf%C3%A9"));

    Json::Value history(Json::objectValue);
    history["order_id"] = Json::UInt64(18446744073709551615ULL);
    history["tracking_number"] = "track /&+?";
    history["extension"] = 1e20;
    history["api_key"] = Json::Value(Json::arrayValue);
    const auto originalHistory = history;
    CHECK(sdk.get_order_history_v5(history) == 0 && history == originalHistory);
    CHECK(matches("GET", "orders/history", Json::Value(),
                  "&extension=1e%2B20&order_id=18446744073709551615&tracking_number=track%20%2F%26%2B%3F"));
    CHECK(sdk.get_order_history_v5() == 0 && matches("GET", "orders/history"));
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    const auto before = transfers;
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value("text"), Json::Value(true), Json::Value(Json::arrayValue)}) {
        CHECK(sdk.get_archived_orders_v5(bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.search_orders_platform(bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.get_order_groups_v5(bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.create_order_platform_custom_field(bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.update_order_platform_custom_field("id", bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.get_order_history_v5(bad) == CRoute4Me::ERR_SYNTAX);
        Json::Value history(Json::objectValue);
        history["tracking_number"] = bad;
        if (!bad.isString()) CHECK(sdk.get_order_history_v5(history) == CRoute4Me::ERR_PARAM_TP);
        history.removeMember("tracking_number");
        history["order_id"] = bad;
        if (!bad.isIntegral()) CHECK(sdk.get_order_history_v5(history) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const auto& bad : {Json::Value(), Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
        Json::Value history(Json::objectValue);
        history["extension"] = bad;
        CHECK(sdk.get_order_history_v5(history) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const char* id : {static_cast<const char*>(nullptr), ""}) {
        CHECK(sdk.update_order_platform_custom_field(id, object) == CRoute4Me::ERR_PARAM);
        CHECK(sdk.delete_order_platform_custom_field(id) == CRoute4Me::ERR_PARAM);
        CHECK(!sdk.get_err_msg().empty());
    }
    CHECK(sdk.update_order_platform_custom_field("escape-failure", object) == CRoute4Me::ERR_CURL);
    CHECK(sdk.delete_order_platform_custom_field("escape-failure") == CRoute4Me::ERR_CURL);
    CRoute4Me badKey("escape-failure");
    CHECK(badKey.get_archived_orders_v5(object) == CRoute4Me::ERR_CURL);
    CHECK(badKey.get_order_history_v5() == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    Json::Value body(Json::objectValue);
    body["order_custom_field_label"] = "label";
    for (int operation = 0; operation < 9; ++operation) {
        auto call = [&] {
            switch (operation) {
            case 0: return sdk.get_archived_orders_v5(body);
            case 1: return sdk.search_orders_platform(body);
            case 2: return sdk.get_order_history_v5();
            case 3: return sdk.get_order_platform_custom_fields();
            case 4: return sdk.create_order_platform_custom_field(body);
            case 5: return sdk.update_order_platform_custom_field("id", body);
            case 6: return sdk.delete_order_platform_custom_field("id");
            case 7: return sdk.get_order_custom_fields_v5();
            default: return sdk.get_order_groups_v5(body);
            }
        };
        status = 200;
        response = "{\"data\":{\"old\":true}}";
        CHECK(call() == 0);
        for (long code : {302L, 403L, 500L}) {
            status = code;
            CHECK(call() == CRoute4Me::ERR_HTTP && sdk.get_json_resp().isNull() && detached());
        }
        status = 200;
        for (const char* invalid : {"not JSON", "{} trailing", "{\"data\":[],\"data\":{}}"}) {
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
        response = "{\"data\":[]}";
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
        CHECK(call() == 0 && sdk.get_json_resp()["data"].isArray() && detached());
    }
    // V4 field definitions and legacy order reads keep their distinct contracts.
    CHECK(sdk.delete_order_custom_user_field(5000000000LL) == 0);
    CHECK(captured.url == "https://api.route4me.com/api.v4/order_custom_user_fields.php?api_key=key%26value");
    CHECK(captured.method == "DELETE" && captured.payload.find("5000000000") != std::string::npos);
    status = 503;
    response = "{\"legacy\":true}";
    CHECK(sdk.get_order("order /&1") == 0 && sdk.get_json_resp()["legacy"] == true);
    CHECK(captured.url == "https://www.route4me.com/api.v4/order.php?api_key=key%26value&order_id=order%20%2F%261");
    CHECK(captured.method == "GET" && captured.payload.empty() && captured.headers.empty() && detached());
    status = 200;
    response = "{\"data\":[]}";
    CHECK(sdk.get_order_platform_custom_fields() == 0 && matches("GET", fields));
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
