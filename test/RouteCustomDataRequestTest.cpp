#include "SimulatedCurl.h"

#include <array>
#include <functional>
#include <iostream>
#include <limits>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "Route custom-data check failed at line " << __LINE__ << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/routes/";

bool matches(const char* method, const std::string& path, const Json::Value& body = Json::Value())
{
    if (captured.method != method || captured.url != base + path + "?api_key=key%26value" ||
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

bool requests(CRoute4Me& sdk)
{
    Json::Value values(Json::objectValue);
    values["service_level"] = "priority";
    values["errors"] = "customer-defined field";
    values["nullable"] = Json::Value();
    values["reserved & / key"] = std::string("caf\xc3\xa9\0text", 10);
    const Json::Value original(values);
    response = Json::FastWriter().write(values);
    CHECK(sdk.get_route_custom_data_v5("route /&+?#%") == 0);
    CHECK(matches("GET", "route%20%2F%26%2B%3F%23%25/custom-data"));
    CHECK(sdk.get_json_resp() == values && sdk.get_raw_resp() == response);
    CHECK(sdk.update_route_custom_data_v5("route", values) == 0);
    CHECK(matches("PUT", "route/custom-data", values) && values == original);
    CHECK(sdk.get_json_resp() == values && sdk.get_raw_resp() == response);
    response = "{}";
    CHECK(sdk.update_route_custom_data_v5(".", Json::Value(Json::objectValue)) == 0);
    CHECK(matches("PUT", "%2E/custom-data", Json::Value(Json::objectValue)));
    CHECK(sdk.get_route_custom_data_v5("..") == 0 && matches("GET", "%2E%2E/custom-data"));
    CHECK(sdk.get_route_custom_data_v5("caf\xc3\xa9") == 0 && matches("GET", "caf%C3%A9/custom-data"));
    Json::Value clearing(Json::objectValue); clearing["key"] = Json::Value();
    response = "{\"errors\":null}";
    CHECK(sdk.update_route_custom_data_v5("route", clearing) == 0 && matches("PUT", "route/custom-data", clearing));
    CHECK(sdk.get_json_resp().isMember("errors") && sdk.get_json_resp()["errors"].isNull());

    Json::Value ids(Json::arrayValue);
    ids.append("route"); ids.append("route"); ids.append("18446744073709551615"); ids.append(std::string("a\0b", 3));
    const Json::Value originalIds(ids);
    Json::Value body; body["route_ids"] = ids;
    for (const char* reply : {R"({"data":{"route":{"errors":"value","nullable":null},"missing":null},"meta":{"wide":18446744073709551615}})",
            R"({"data":[{"route":{"key":"one"}},{"route":{"key":"two"}},{"missing":null}],"extra":true})",
            R"({"data":[]})", R"({"data":{}})"}) {
        response = reply;
        CHECK(sdk.get_bulk_route_custom_data_v5(ids) == 0 && matches("POST", "custom-data/bulk", body));
        CHECK(ids == originalIds && sdk.get_raw_resp() == response);
        CHECK(sdk.get_json_resp()["data"].isArray() || sdk.get_json_resp()["data"].isObject());
    }
    response = R"(["errors","same","same","caf\u00e9"] )";
    CHECK(sdk.get_route_custom_data_keys_v5() == 0 && matches("GET", "custom-data/keys"));
    CHECK(sdk.get_json_resp().size() == 4 && sdk.get_json_resp()[1] == sdk.get_json_resp()[2]);
    response = "[]";
    return sdk.get_route_custom_data_keys_v5() == 0 && sdk.get_json_resp().empty();
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    CHECK(sdk.get_route_custom_data_v5(nullptr) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_route_custom_data_v5("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.update_route_custom_data_v5("", Json::Value(Json::objectValue)) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    for (const auto& invalid : {Json::Value(), Json::Value(1), Json::Value(Json::arrayValue)})
        CHECK(sdk.update_route_custom_data_v5("route", invalid) == CRoute4Me::ERR_PARAM_TP);
    for (const auto& invalid : {Json::Value(1), Json::Value(1.0), Json::Value(true), Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
        Json::Value data; data["key"] = invalid;
        CHECK(sdk.update_route_custom_data_v5("route", data) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const auto& invalid : {Json::Value(), Json::Value(Json::objectValue), Json::Value(Json::arrayValue)})
        CHECK(sdk.get_bulk_route_custom_data_v5(invalid) == CRoute4Me::ERR_PARAM_TP);
    for (const auto& invalid : {Json::Value(""), Json::Value(), Json::Value(1), Json::Value(Json::objectValue)}) {
        Json::Value ids(Json::arrayValue); ids.append(invalid);
        CHECK(sdk.get_bulk_route_custom_data_v5(ids) == CRoute4Me::ERR_PARAM_TP);
    }
    CHECK(sdk.get_route_custom_data_v5("escape-failure") == CRoute4Me::ERR_CURL);
    CRoute4Me noKey(""), badKey("escape-failure");
    CHECK(noKey.get_route_custom_data_keys_v5() == CRoute4Me::ERR_PARAM);
    CHECK(badKey.get_route_custom_data_keys_v5() == CRoute4Me::ERR_CURL);
    return transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    Json::Value values; values["key"] = "value";
    Json::Value ids(Json::arrayValue); ids.append("route");
    const std::array<std::function<int()>, 4> calls{{
        [&] { return sdk.get_route_custom_data_v5("route"); },
        [&] { return sdk.update_route_custom_data_v5("route", values); },
        [&] { return sdk.get_bulk_route_custom_data_v5(ids); },
        [&] { return sdk.get_route_custom_data_keys_v5(); }
    }};
    const std::array<const char*, 4> good{{"{\"key\":\"value\"}", "{}", "{\"data\":{}}", "[]"}};
    struct Failure { long http; const char* body; int error; };
    for (unsigned i = 0; i < calls.size(); ++i) {
        for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{403, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"key\":\"a\",\"key\":\"b\"}", CRoute4Me::ERR_JSON},
                Failure{200, "null", CRoute4Me::ERR_JSON}, Failure{200, "true", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"],\"detail\":\"retained\"}", CRoute4Me::ERR_API}}) {
            status = 200; response = good[i];
            CHECK(calls[i]() == 0);
            status = failure.http; response = failure.body;
            CHECK(calls[i]() == failure.error && sdk.get_err_code() == failure.error && detached());
            CHECK(sdk.get_raw_resp() == response);
            CHECK(!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("key"));
        }
        CHECK(sdk.get_json_resp()["detail"] == "retained");
        status = 200; response = good[i];
        transferResult = CURLE_RECV_ERROR;
        CHECK(calls[i]() == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK(calls[i]() == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        CHECK(calls[i]() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(calls[i]() == 0 && detached());
    }
    for (const char* bad : {"[]", "{\"key\":1}", "{\"key\":true}", "{\"key\":{}}", "{\"key\":[]}"}) {
        response = bad;
        CHECK(calls[0]() == CRoute4Me::ERR_JSON && calls[1]() == CRoute4Me::ERR_JSON);
    }
    for (const char* bad : {"{}", "[]", "{\"data\":null}", "{\"data\":1}"}) {
        response = bad;
        CHECK(calls[2]() == CRoute4Me::ERR_JSON);
    }
    for (const char* bad : {"{}", "[1]", "[null]", "[true]"}) {
        response = bad;
        CHECK(calls[3]() == CRoute4Me::ERR_JSON);
    }
    response = "{\"errors\":\"custom field\"}";
    CHECK(calls[0]() == 0 && calls[1]() == 0);
    CHECK(calls[2]() == CRoute4Me::ERR_API && calls[3]() == CRoute4Me::ERR_API);
    CHECK(sdk.get_routes_v5() == CRoute4Me::ERR_API);
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback && detached());
    status = 200; response = "{}";
    CHECK(calls[0]() == 0 && matches("GET", "route/custom-data"));
    status = 204; response.clear();
    CHECK(sdk.delete_customer_v5("customer") == 0);
    CHECK(calls[0]() == CRoute4Me::ERR_CURL_EMPTY);
    status = 200; response = "csv data";
    CHECK(sdk.export_tracking_history_v5(Json::Value(Json::objectValue)) == 0 && sdk.get_raw_resp() == response);
    response = "{}";
    CHECK(calls[1]() == 0 && matches("PUT", "route/custom-data", values));
    response = R"({"legacy":true})";
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    response = "[]";
    return calls[3]() == 0 && matches("GET", "custom-data/keys");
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
