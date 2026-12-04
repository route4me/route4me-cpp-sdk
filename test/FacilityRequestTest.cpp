#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/facilities";

bool matches(const char* method, const std::string& path, const Json::Value& body = Json::Value(), const std::string& query = "")
{
    CHECK(captured.method == method && captured.url == base + path + "?api_key=key%26value" + query);
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    if (body.isNull()) CHECK(captured.payload.empty());
    else {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        Json::Value decoded;
        std::string errors;
        std::istringstream input(captured.payload);
        CHECK(Json::parseFromStream(reader, input, &decoded, &errors) && decoded == body);
    }
    return true;
}

int call(CRoute4Me& sdk, int operation, const char* id = "id", const Json::Value& data = Json::Value(Json::objectValue))
{
    switch (operation) {
    case 0: return sdk.get_facilities_v5(data);
    case 1: return sdk.get_facility_v5(id);
    case 2: return sdk.create_facility_v5(data);
    case 3: return sdk.update_facility_v5(id, data);
    case 4: return sdk.delete_facility_v5(id);
    case 5: return sdk.get_facility_types_v5();
    default: return sdk.get_facility_type_v5(9);
    }
}

bool requests(CRoute4Me& sdk)
{
    response = "{\"data\":[],\"total\":5000000000,\"next_page_url\":\"https://example.invalid/next\"}";
    const auto before = transfers;
    CHECK(sdk.get_facilities_v5() == 0 && transfers == before + 1 && matches("GET", ""));
    CHECK(sdk.get_json_resp()["total"].asInt64() == 5000000000LL && sdk.get_raw_resp() == response);
    CHECK(sdk.get_json_resp()["next_page_url"] == "https://example.invalid/next");
    Json::Value options(Json::objectValue);
    options["api_key"] = Json::Value(Json::arrayValue);
    options["page"] = 2;
    options["per_page"] = 10;
    options["status"] = 1;
    options["facility_type_id"] = Json::Int64(5000000000LL);
    options["search_query"] = "Depot /&+? caf\xc3\xa9";
    options["filters"] = "{\"status\":1}";
    options["extension"] = Json::UInt64(18446744073709551615ULL);
    options["empty"] = "";
    options["flag"] = false;
    const auto originalOptions = options;
    CHECK(sdk.get_facilities_v5(options) == 0 && options == originalOptions);
    CHECK(matches("GET", "", Json::Value(), "&extension=18446744073709551615&facility_type_id=5000000000&filters=%7B%22status%22%3A1%7D&flag=0&page=2&per_page=10&search_query=Depot%20%2F%26%2B%3F%20caf%C3%A9&status=1"));
    Json::Value numeric(Json::objectValue);
    numeric["extension"] = 1e31;
    const auto originalNumeric = numeric;
    CHECK(sdk.get_facilities_v5(numeric) == 0 && numeric == originalNumeric);
    CHECK(captured.url.find("%2B") != std::string::npos && captured.url.find('+') == std::string::npos);

    const char* id = "facility /&+? caf\xc3\xa9";
    const std::string encoded = "/facility%20%2F%26%2B%3F%20caf%C3%A9";
    response = "{\"facility_id\":\"one\",\"status\":1,\"extra\":null}";
    CHECK(sdk.get_facility_v5(id) == 0 && matches("GET", encoded));
    CHECK(sdk.get_json_resp()["status"] == 1 && sdk.get_json_resp().isMember("extra"));
    CHECK(sdk.get_facility_v5(".") == 0 && matches("GET", "/%2E"));
    CHECK(sdk.get_facility_v5("..") == 0 && matches("GET", "/%2E%2E"));
    Json::Value data(Json::objectValue);
    data["facility_alias"] = "Depot /&+? caf\xc3\xa9";
    data["address"] = "Example address";
    data["coordinates"]["lat"] = -33.865;
    data["coordinates"]["lng"] = 151.209;
    Json::Value type(Json::objectValue);
    type["facility_type_id"] = 1;
    type["is_default"] = false;
    data["facility_types"].append(type);
    data["facility_types"].append(type);
    data["custom_data"]["remove"] = Json::Value();
    data["extension"]["wide"] = Json::UInt64(18446744073709551615ULL);
    data["api_key"] = "body-only";
    const auto original = data;
    CHECK(sdk.create_facility_v5(data) == 0 && data == original && matches("POST", "", original));
    CHECK(sdk.update_facility_v5(id, data) == 0 && data == original && matches("PUT", encoded, original));
    response = "[{\"facility_id\":\"remaining\"}]";
    CHECK(sdk.delete_facility_v5(id) == 0 && matches("DELETE", encoded) && sdk.get_json_resp().isArray());
    response = "[]";
    CHECK(sdk.delete_facility_v5(id) == 0 && sdk.get_json_resp().empty() && sdk.get_raw_resp() == response);
    response = "{\"data\":[{\"facility_type_id\":1,\"facility_type_alias\":\"Depot\"}]}";
    CHECK(sdk.get_facility_types_v5() == 0 && matches("GET", "/types") && sdk.get_json_resp()["data"].isArray());
    response = "{\"facility_type_id\":9223372036854775807,\"facility_type_alias\":\"Depot\"}";
    CHECK(sdk.get_facility_type_v5(9223372036854775807LL) == 0 && matches("GET", "/types/9223372036854775807"));
    CHECK(sdk.get_json_resp()["facility_type_id"].asInt64() == 9223372036854775807LL);
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (int operation : {1, 3, 4}) {
        CHECK(call(sdk, operation, nullptr) == CRoute4Me::ERR_PARAM);
        CHECK(call(sdk, operation, "") == CRoute4Me::ERR_PARAM);
        CHECK(call(sdk, operation, "escape-failure") == CRoute4Me::ERR_CURL);
    }
    CHECK(sdk.get_facility_type_v5(0) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_facility_type_v5(-1) == CRoute4Me::ERR_PARAM);
    for (const auto& invalid : {Json::Value(), Json::Value("text"), Json::Value(1), Json::Value(true), Json::Value(Json::arrayValue)}) {
        CHECK(sdk.get_facilities_v5(invalid) == CRoute4Me::ERR_SYNTAX);
        for (int operation : {2, 3}) CHECK(call(sdk, operation, "id", invalid) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const char* field : {"page", "per_page", "status", "facility_type_id"}) {
        Json::Value options(Json::objectValue);
        options[field] = "1";
        CHECK(sdk.get_facilities_v5(options) == CRoute4Me::ERR_PARAM_TP);
        options[field] = 1.5;
        CHECK(sdk.get_facilities_v5(options) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const char* field : {"filters", "search_query"}) {
        Json::Value options(Json::objectValue);
        options[field] = 1;
        CHECK(sdk.get_facilities_v5(options) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const auto& invalid : {Json::Value(), Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
        Json::Value options(Json::objectValue);
        options["order_by"] = invalid;
        CHECK(sdk.get_facilities_v5(options) == CRoute4Me::ERR_PARAM_TP);
    }
    Json::Value options(Json::objectValue);
    options["search_query"] = "escape-failure";
    CHECK(sdk.get_facilities_v5(options) == CRoute4Me::ERR_CURL);
    CRoute4Me badKey("escape-failure");
    for (int operation = 0; operation < 7; ++operation) CHECK(call(badKey, operation) == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (int operation = 0; operation < 7; ++operation) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{404, "{}", CRoute4Me::ERR_HTTP},
                Failure{406, "{}", CRoute4Me::ERR_HTTP}, Failure{500, "{}", CRoute4Me::ERR_HTTP},
                Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "not JSON", CRoute4Me::ERR_JSON},
                Failure{200, "{} trailing", CRoute4Me::ERR_JSON}, Failure{200, "{\"data\":[],\"data\":{}}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = "{\"stale\":true}";
            CHECK(call(sdk, operation) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call(sdk, operation) == failure.error && transfers == before + 1);
            CHECK(!sdk.get_json_resp().isMember("stale") && sdk.get_raw_resp() == response && detached());
        }
        status = 200; response = "{}";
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
    Json::Value ids(Json::arrayValue);
    ids.append("one");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = "[]";
    CHECK(sdk.delete_facility_v5("id") == 0 && matches("DELETE", "/id") && sdk.get_json_resp().isArray());
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_vehicles(2, 10) == 0 && sdk.get_json_resp()["legacy"] == true);
    CHECK(captured.method == "GET" && captured.headers.empty() && captured.payload.empty() && detached());
    responseHeaders.clear(); status = 200; response = "{\"data\":[]}";
    return sdk.get_facility_types_v5() == 0 && matches("GET", "/types");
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
