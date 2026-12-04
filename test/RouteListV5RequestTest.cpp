#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/routes";
const char* paths[] = {"", "/paginate", "/fallback/paginate", "/fallback", "/datatable",
                       "/fallback/datatable", "/datatable/config", "/fallback/datatable/config"};

int call(CRoute4Me& sdk, int operation, const Json::Value& body = Json::Value(Json::objectValue),
         const Json::Value& query = Json::Value(Json::objectValue))
{
    switch (operation) {
    case 0: return sdk.get_routes_v5(body, query);
    case 1: return sdk.get_routes_paginated_v5(query);
    case 2: return sdk.get_routes_fallback_paginated_v5(query);
    case 3: return sdk.get_routes_fallback_v5(query);
    case 4: return sdk.get_route_datatable_v5(body);
    case 5: return sdk.get_route_fallback_datatable_v5(body);
    case 6: return sdk.get_route_datatable_config_v5();
    default: return sdk.get_route_fallback_datatable_config_v5();
    }
}

bool matches(int operation, const Json::Value& body = Json::Value(Json::objectValue), const std::string& query = "")
{
    const bool post = operation == 0 || operation == 4 || operation == 5;
    CHECK(captured.method == (post ? "POST" : "GET"));
    CHECK(captured.url == base + paths[operation] + "?api_key=key%26value" + query);
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    if (!post) CHECK(captured.payload.empty());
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

bool requests(CRoute4Me& sdk)
{
    Json::Value body(Json::objectValue);
    body["query"] = "caf\xc3\xa9 / &+?";
    body["page"] = 2;
    body["per_page"] = 17;
    body["timezone"] = "America/New_York";
    body["directions"] = false;
    body["notes"] = true;
    body["filters"]["route_id"].append("route-A");
    body["filters"]["route_id"].append("route-A");
    body["extension"]["wide"] = std::numeric_limits<Json::UInt64>::max();
    body["extension"]["null"] = Json::Value();
    body["api_key"] = "body-only";
    const auto originalBody = body;
    Json::Value query(Json::objectValue);
    query["api_key"] = Json::Value(Json::arrayValue);
    query["directions"] = false;
    query["limit"] = std::numeric_limits<Json::UInt64>::max();
    query["notes"] = true;
    query["offset"] = Json::Int64(5000000000LL);
    query["page"] = 2;
    query["per_page"] = 17;
    query["query &"] = "caf\xc3\xa9 /+";
    query["route_id"] = "route-A,route-B";
    query["scientific"] = 1.0e20;
    const auto originalQuery = query;
    const std::string encoded = "&directions=0&limit=18446744073709551615&notes=1&offset=5000000000&page=2&per_page=17"
                                "&query%20%26=caf%C3%A9%20%2F%2B&route_id=route-A%2Croute-B&scientific=1e%2B20";
    for (int operation = 0; operation < 8; ++operation) {
        response = operation == 0 || operation == 3 || operation == 4 ?
            "[{\"route_id\":\"route-A\",\"member_id\":5000000000}]" :
            "{\"data\":[{\"route_id\":\"route-A\"}],\"meta\":{\"total\":5000000000},\"extension\":null}";
        const auto before = transfers;
        CHECK(call(sdk, operation, body, query) == 0 && transfers == before + 1);
        CHECK(body == originalBody && query == originalQuery);
        CHECK(matches(operation, originalBody, operation < 4 ? encoded : ""));
        CHECK(sdk.get_raw_resp() == response);
        if (sdk.get_json_resp().isArray()) CHECK(sdk.get_json_resp()[0]["member_id"].asUInt64() == 5000000000ULL);
        else CHECK(sdk.get_json_resp()["meta"]["total"].asUInt64() == 5000000000ULL);
    }
    response = "[]";
    CHECK(sdk.get_routes_v5() == 0 && matches(0) && sdk.get_json_resp().empty());
    CHECK(sdk.get_routes_paginated_v5() == 0 && matches(1));
    CHECK(sdk.get_routes_fallback_paginated_v5() == 0 && matches(2));
    CHECK(sdk.get_routes_fallback_v5() == 0 && matches(3));
    response = "{\"data\":[],\"meta\":{\"total\":0},\"links\":{\"next\":\"https://example.invalid/next\"}}";
    const auto before = transfers;
    CHECK(sdk.get_routes_paginated_v5() == 0 && transfers == before + 1 && matches(1));
    CHECK(sdk.get_json_resp()["links"]["next"] == "https://example.invalid/next");
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"), Json::Value(Json::arrayValue)}) {
        for (int operation : {0, 4, 5}) CHECK(call(sdk, operation, bad) == CRoute4Me::ERR_PARAM_TP);
        for (int operation = 0; operation < 4; ++operation)
            CHECK(call(sdk, operation, Json::Value(Json::objectValue), bad) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const auto& bad : {Json::Value(), Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
        Json::Value query(Json::objectValue);
        query["option"] = bad;
        for (int operation = 0; operation < 4; ++operation)
            CHECK(call(sdk, operation, Json::Value(Json::objectValue), query) == CRoute4Me::ERR_PARAM_TP);
    }
    Json::Value query(Json::objectValue);
    query["query"] = "escape-failure";
    for (int operation = 0; operation < 4; ++operation)
        CHECK(call(sdk, operation, Json::Value(Json::objectValue), query) == CRoute4Me::ERR_CURL);
    CRoute4Me badKey("escape-failure");
    for (int operation = 0; operation < 8; ++operation) CHECK(call(badKey, operation) == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (int operation = 0; operation < 8; ++operation) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{403, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{\"data\":[]}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "[", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"data\":1,\"data\":2}", CRoute4Me::ERR_JSON}, Failure{200, "1", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = "{\"stale\":true}";
            CHECK(call(sdk, operation) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call(sdk, operation) == failure.error && transfers == before + 1 && detached());
            CHECK(!sdk.get_json_resp().isMember("stale") && sdk.get_raw_resp() == response);
        }
        status = 200; response = "[]";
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
    Json::Value ids(Json::arrayValue);
    ids.append("one");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = "{\"data\":[]}";
    CHECK(sdk.get_routes_paginated_v5() == 0 && matches(1) && !sdk.get_json_resp().isMember("jobId"));
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_route_q() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/optimization_problem.php?api_key=key%26value&limit=10&offset=0");
    status = 200; response = "{}"; responseHeaders.clear();
    return sdk.get_route_datatable_config_v5() == 0 && matches(6);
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
