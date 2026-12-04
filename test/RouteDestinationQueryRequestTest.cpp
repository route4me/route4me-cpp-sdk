#include "SimulatedCurl.h"

#include <array>
#include <functional>
#include <iostream>
#include <limits>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "Destination query check failed at line " << __LINE__ << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/route-destinations";

bool matches(const char* method, const std::string& suffix, const Json::Value& body)
{
    if (captured.method != method || captured.url != base + suffix ||
        captured.headers != std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} ||
        usedMime || usedHeaderCallback || !detached()) return false;
    if (body.isNull()) return captured.payload.empty();
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value parsed;
    std::string errors;
    std::istringstream input(captured.payload);
    return Json::parseFromStream(reader, input, &parsed, &errors) && parsed == body;
}

bool run(CRoute4Me& sdk)
{
    Json::Value list, sequence, columns;
    list["filters"]["route_id"] = "route";
    list["filters"]["member_id"] = std::numeric_limits<Json::UInt64>::max();
    list["page"] = 1;
    list["per_page"] = 100;
    list["fields"].append("route_destination_id");
    list["fields"].append("route_destination_id");
    list["order_by"][0].append("arrival_time");
    list["order_by"][0].append("desc");
    list["route"]["filters"]["schedule_date"].append("2026-12-03");
    list["extension"]["nullable"] = Json::Value();
    list["extension"]["text"] = std::string("caf\xc3\xa9\0note", 10);
    sequence["coordinates"][0]["lat"] = 50.4501;
    sequence["coordinates"][0]["lng"] = 30.5234;
    sequence["coordinates"][1]["lat"] = 51;
    sequence["coordinates"][1]["lng"] = -0.1278;
    sequence["extension"] = Json::Value();
    columns["columns_configurator_key"] = "view & key";
    columns["order"].append("destination_alias");
    columns["order"].append("sequence_no");
    columns["order"].append("destination_alias");
    columns["extension"] = Json::Value();
    const auto originalList = list, originalSequence = sequence, originalColumns = columns;
    struct Operation {
        std::function<int()> call;
        const char* method;
        const char* suffix;
        Json::Value body;
        const char* good;
    };
    const std::array<Operation, 8> operations{{
        {[&] { return sdk.get_route_destination_v5("id /&"); }, "GET", "/id%20%2F%26?api_key=key%26value", {}, R"({"route_destination_id":18446744073709551615,"nested":{"optional":null}})"},
        {[&] { return sdk.get_route_destination_by_label_v5("label & +"); }, "GET", "/sorting?api_key=key%26value&label_code=label%20%26%20%2B", {}, R"({"destination_id":5000000000,"path":null})"},
        {[&] { return sdk.get_route_destinations_by_order_v5("order /"); }, "GET", "/order/order%20%2F?api_key=key%26value", {}, R"({"items":[{"destination_uuid":"one"},{"destination_uuid":"one"}],"metadata":{"next":null}})"},
        {[&] { return sdk.get_route_destination_columns_v5("view & key"); }, "GET", "/columns?api_key=key%26value&columns_configurator_key=view%20%26%20key", {}, R"({"categories":[{"category":"Info","columns":[]}],"order":["a"],"default_order":["b"],"extra":null})"},
        {[&] { return sdk.get_route_destination_fields_v5(); }, "GET", "/list/fields?api_key=key%26value", {}, R"({"fields":[{"label":"ID","value":"id","kind":"static","type":"integer"}],"extra":true})"},
        {[&] { return sdk.get_route_destinations_list_v5(list); }, "POST", "/list?api_key=key%26value", list, R"({"items":[{"route_destination_id":18446744073709551615}],"next":null,"extra":[0,false]})"},
        {[&] { return sdk.get_route_destination_sequence_v5(sequence); }, "POST", "/sequence?api_key=key%26value", sequence, R"({"optimized_sequence":[1,0],"extra":null})"},
        {[&] { return sdk.update_route_destination_columns_v5(columns); }, "PUT", "/columns?api_key=key%26value", columns, R"({"order":["destination_alias","sequence_no","destination_alias"],"extra":true})"}
    }};
    for (const auto& op : operations) {
        status = 200; response = op.good;
        const auto before = transfers;
        CHECK(op.call() == 0 && transfers == before + 1 && matches(op.method, op.suffix, op.body));
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp().isObject());
    }
    CHECK(list == originalList && sequence == originalSequence && columns == originalColumns);
    response = "{}";
    CHECK(sdk.get_route_destination_v5(".") == 0 && matches("GET", "/%2E?api_key=key%26value", {}));
    CHECK(sdk.get_route_destination_v5("..") == 0 && matches("GET", "/%2E%2E?api_key=key%26value", {}));
    CHECK(sdk.get_route_destination_v5(std::string("x\0y", 3)) == 0 && matches("GET", "/x%00y?api_key=key%26value", {}));
    CHECK(sdk.get_route_destination_by_label_v5("caf\xc3\xa9") == 0 && matches("GET", "/sorting?api_key=key%26value&label_code=caf%C3%A9", {}));

    const auto before = transfers;
    CHECK(sdk.get_route_destination_v5("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_route_destination_by_label_v5("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_route_destinations_by_order_v5("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_route_destination_columns_v5("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_route_destination_v5("escape-failure") == CRoute4Me::ERR_CURL);
    CHECK(sdk.get_route_destination_by_label_v5("escape-failure") == CRoute4Me::ERR_CURL);
    CHECK(sdk.get_route_destination_columns_v5("escape-failure") == CRoute4Me::ERR_CURL);
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
        CHECK(sdk.get_route_destinations_list_v5(bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.get_route_destination_sequence_v5(bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.update_route_destination_columns_v5(bad) == CRoute4Me::ERR_PARAM_TP);
    }
    auto bad = list; bad["filters"] = Json::Value(Json::arrayValue);
    CHECK(sdk.get_route_destinations_list_v5(bad) == CRoute4Me::ERR_PARAM_TP);
    for (const auto& invalid : {Json::Value(), Json::Value("50"), Json::Value(true)}) {
        bad = sequence; bad["coordinates"][0]["lat"] = invalid;
        CHECK(sdk.get_route_destination_sequence_v5(bad) == CRoute4Me::ERR_PARAM_TP);
        bad = sequence; bad["coordinates"][0]["lng"] = invalid;
        CHECK(sdk.get_route_destination_sequence_v5(bad) == CRoute4Me::ERR_PARAM_TP);
    }
    bad = sequence; bad["coordinates"] = Json::Value(Json::arrayValue);
    CHECK(sdk.get_route_destination_sequence_v5(bad) == CRoute4Me::ERR_PARAM_TP);
    bad = columns; bad["order"].append(1);
    CHECK(sdk.update_route_destination_columns_v5(bad) == CRoute4Me::ERR_PARAM_TP);
    bad = columns; bad["columns_configurator_key"] = "";
    CHECK(sdk.update_route_destination_columns_v5(bad) == CRoute4Me::ERR_PARAM_TP);
    CRoute4Me noKey(""), badKey("escape-failure");
    CHECK(noKey.get_route_destination_fields_v5() == CRoute4Me::ERR_PARAM);
    CHECK(badKey.get_route_destination_fields_v5() == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached() && sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());

    struct Failure { long http; const char* body; int error; };
    for (const auto& op : operations) {
        for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{403, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"field\":1,\"field\":2}", CRoute4Me::ERR_JSON}, Failure{200, "[]", CRoute4Me::ERR_JSON},
                Failure{200, "false", CRoute4Me::ERR_JSON}, Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = op.good;
            CHECK(op.call() == 0);
            status = failure.http; response = failure.body;
            CHECK(op.call() == failure.error && sdk.get_err_code() == failure.error && detached());
            CHECK(sdk.get_raw_resp() == response);
        }
        status = 200; response = op.good;
        transferResult = CURLE_RECV_ERROR;
        CHECK(op.call() == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK; failInfo = true;
        CHECK(op.call() == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false; failSetopt = true;
        const auto count = transfers;
        CHECK(op.call() == CRoute4Me::ERR_CURL_RESP && transfers == count && detached());
        failSetopt = false;
        CHECK(op.call() == 0 && matches(op.method, op.suffix, op.body));
    }
    for (unsigned i : {2u, 3u, 4u, 5u, 6u, 7u}) {
        response = "{}";
        CHECK(operations[i].call() == CRoute4Me::ERR_JSON && sdk.get_json_resp().empty());
    }
    for (const char* malformed : {R"({"optimized_sequence":[-1]})", R"({"optimized_sequence":[1.0]})", R"({"optimized_sequence":["0"]})"}) {
        response = malformed;
        CHECK(operations[6].call() == CRoute4Me::ERR_JSON);
    }
    response = R"({"order":[]})";
    columns["order"] = Json::Value(Json::arrayValue);
    CHECK(sdk.update_route_destination_columns_v5(columns) == 0);
    response = R"({"items":[]})";
    CHECK(operations[2].call() == 0 && operations[5].call() == 0);
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: previous\r\nLocation: previous\r\n\r\n";
    Json::Value ids(Json::arrayValue); ids.append("vehicle");
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback && detached());
    status = 200; response = operations[4].good;
    CHECK(operations[4].call() == 0 && matches(operations[4].method, operations[4].suffix, {}));
    response = R"({"errors":"ordinary dictionary key"})";
    CHECK(sdk.get_route_custom_data_v5("route") == 0);
    CHECK(operations[0].call() == CRoute4Me::ERR_API);
    response = R"({"legacy":true})";
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    response = operations[0].good;
    return operations[0].call() == 0 && matches(operations[0].method, operations[0].suffix, {});
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    { CRoute4Me sdk("key&value"); passed = run(sdk); }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
