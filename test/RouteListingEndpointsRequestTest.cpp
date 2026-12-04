#include "SimulatedCurl.h"
#include <iostream>
#include <limits>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)

int call(CRoute4Me& sdk, bool web, const Json::Value& body = Json::Value(Json::objectValue),
         const Json::Value& query = Json::Value(Json::objectValue))
{
    return web ? sdk.get_routes_web_v5(query) : sdk.get_routes_list_v5(body, query);
}

bool matches(bool web, const Json::Value& body = Json::Value(Json::objectValue), const std::string& query = "")
{
    CHECK(captured.method == (web ? "GET" : "POST"));
    const std::string endpoint = web ? "https://wh.route4me.com/modules/webapi/v5.0/routes" :
                                      "https://wh.route4me.com/modules/api/v5.0/routes/list";
    CHECK(captured.url == endpoint + "?api_key=key%26value" + query);
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    if (web) CHECK(captured.payload.empty());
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
    body["filters"]["route_id"] = "body-route-A,body-route-B";
    body["extension"]["values"].append("duplicate");
    body["extension"]["values"].append("duplicate");
    body["extension"]["null"] = Json::Value();
    body["extension"]["wide"] = std::numeric_limits<Json::UInt64>::max();
    body["api_key"] = "body-only";
    const auto originalBody = body;
    Json::Value query(Json::objectValue);
    query["api_key"] = Json::Value(Json::arrayValue);
    query["directions"] = false;
    query["end_date"] = Json::Int64(5000000000LL);
    query["limit"] = std::numeric_limits<Json::UInt64>::max();
    query["notes"] = true;
    query["offset"] = Json::UInt64(5000000001ULL);
    query["query"] = "caf\xc3\xa9 /+&?";
    query["query &"] = std::string("x\0y", 3);
    query["route_id"] = "query-route-A,query-route-B";
    query["route_path_output"] = "Encoded";
    query["scientific"] = 1.0e20;
    query["start_date"] = 0;
    const auto originalQuery = query;
    const std::string encoded = "&directions=0&end_date=5000000000&limit=18446744073709551615&notes=1&offset=5000000001"
        "&query=caf%C3%A9%20%2F%2B%26%3F&query%20%26=x%00y&route_id=query-route-A%2Cquery-route-B"
        "&route_path_output=Encoded&scientific=1e%2B20&start_date=0";
    for (bool web : {false, true}) {
        response = "{\"data\":[{\"route_id\":\"route-A\",\"extension\":null}],\"meta\":{\"total\":5000000000},"
                   "\"links\":{\"next\":\"https://example.invalid/next\"},\"extension\":true}";
        auto before = transfers;
        CHECK(call(sdk, web, body, query) == 0 && transfers == before + 1);
        CHECK(body == originalBody && query == originalQuery && matches(web, body, encoded));
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["data"][0]["route_id"] == "route-A");
        CHECK(sdk.get_json_resp()["meta"]["total"].asUInt64() == 5000000000ULL);
        CHECK(sdk.get_json_resp()["links"]["next"] == "https://example.invalid/next");
        CHECK(sdk.get_json_resp()["extension"] == true);
        response = "{\"data\":[],\"meta\":{\"total\":0},\"links\":{\"next\":null}}";
        CHECK(call(sdk, web) == 0 && matches(web) && sdk.get_json_resp()["data"].empty());
    }
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"), Json::Value(Json::arrayValue)}) {
        CHECK(sdk.get_routes_list_v5(bad) == CRoute4Me::ERR_PARAM_TP);
        for (bool web : {false, true}) CHECK(call(sdk, web, Json::Value(Json::objectValue), bad) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const auto& bad : {Json::Value(), Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
        Json::Value query(Json::objectValue);
        query["filter"] = bad;
        for (bool web : {false, true}) CHECK(call(sdk, web, Json::Value(Json::objectValue), query) == CRoute4Me::ERR_PARAM_TP);
    }
    Json::Value query(Json::objectValue);
    query["query"] = "escape-failure";
    CRoute4Me badKey("escape-failure");
    for (bool web : {false, true}) {
        CHECK(call(sdk, web, Json::Value(Json::objectValue), query) == CRoute4Me::ERR_CURL);
        CHECK(call(badKey, web) == CRoute4Me::ERR_CURL);
    }
    CHECK(transfers == before && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (bool web : {false, true}) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{403, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{\"data\":[]}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "[", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"data\":1,\"data\":2}", CRoute4Me::ERR_JSON}, Failure{200, "1", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = "{\"stale\":true}";
            CHECK(call(sdk, web) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call(sdk, web) == failure.error && transfers == before + 1 && detached());
            CHECK(!sdk.get_json_resp().isMember("stale") && sdk.get_raw_resp() == response);
        }
        status = 200; response = "{\"data\":[]}";
        transferResult = CURLE_RECV_ERROR;
        CHECK(call(sdk, web) == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK(call(sdk, web) == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        CHECK(call(sdk, web) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call(sdk, web) == 0 && matches(web));
    }
    Json::Value ids(Json::arrayValue);
    ids.append("one");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = "{\"data\":[]}";
    CHECK(sdk.get_routes_list_v5() == 0 && matches(false));
    CHECK(sdk.get_routes_web_v5() == 0 && matches(true) && !sdk.get_json_resp().isMember("jobId"));
    CHECK(sdk.get_routes_v5() == 0 && captured.method == "POST");
    CHECK(captured.url == "https://wh.route4me.com/modules/api/v5.0/routes?api_key=key%26value");
    CHECK(sdk.get_routes_paginated_v5() == 0 && captured.method == "GET" && captured.payload.empty());
    CHECK(captured.url == "https://wh.route4me.com/modules/api/v5.0/routes/paginate?api_key=key%26value");
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_route_q() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/optimization_problem.php?api_key=key%26value&limit=10&offset=0");
    responseHeaders.clear(); status = 200; response = "{}";
    return sdk.get_routes_web_v5() == 0 && matches(true);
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
