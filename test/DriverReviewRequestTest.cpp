#include "SimulatedCurl.h"
#include <iostream>
#include <limits>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(x) do { if (!(x)) { std::cerr << "Driver review check failed at line " << __LINE__ << ": " << #x << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/driver-reviews";
const char* methods[] = {"POST", "GET", "PATCH", "PUT", "GET", "GET", "GET", "POST"};
const char* replies[] = {
    R"({"rating_id":"new","rating":3.8,"review":"Example","extension":null})",
    R"({"rating_id":"id","rating":3.5,"added_at":"2020-11-22T01:43:45-07:00"})",
    R"({"rating_id":"id","rating":3.8,"review":"Changed"})",
    R"({"rating_id":"id","rating":4,"review":"Changed with PUT"})",
    R"({"data":[{"rating_id":"id","rating":3.6}],"simple_pagination":{"current_page":0,"next":"https://example.invalid/next"},"total":[{"type":3,"quantity":5000000000}]})",
    R"({"data":{"question":"Example?","extension":null},"metadata":{"wide":18446744073709551615}})",
    R"({"logo_path":"default.jpg","question":"Example?","extension":{"null":null}})",
    // Synthetic object: official settings-upload fixtures document failures only.
    R"({"status":true,"extension":{"retained":true}})"
};

int call(CRoute4Me& sdk, int op, const Json::Value& body = Json::Value(Json::objectValue),
         const char* id = "id", const Json::Value& options = Json::Value(Json::objectValue))
{
    switch (op) {
    case 0: return sdk.create_driver_review_v5(body);
    case 1: return sdk.get_driver_review_v5(id);
    case 2: return sdk.update_driver_review_v5(id, body);
    case 3: return sdk.update_driver_review_put_v5(id, body);
    case 4: return sdk.get_driver_reviews_v5(options);
    case 5: return sdk.get_driver_review_settings_v5(id);
    case 6: return sdk.get_driver_review_settings_by_member_v5();
    default: return sdk.upload_driver_review_settings_v5(body);
    }
}

bool matches(int op, const std::string& id = "id", const Json::Value& body = Json::Value(Json::objectValue),
             const std::string& extraQuery = "")
{
    const std::string path = op >= 1 && op <= 3 ? "/" + id : op == 5 ? "/settings/get" :
                             op == 6 ? "/settings/get-by-member" : op == 7 ? "/settings/upload" : "";
    const std::string query = op == 5 ? "&tracking_number=" + id : extraQuery;
    CHECK(captured.url == base + path + "?api_key=key%26value" + query && captured.method == methods[op]);
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    if (op == 0 || op == 2 || op == 3 || op == 7) {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        Json::Value actual;
        std::string errors;
        std::istringstream input(captured.payload);
        CHECK(Json::parseFromStream(reader, input, &actual, &errors) && actual == body);
    } else CHECK(captured.payload.empty());
    return true;
}

bool requests(CRoute4Me& sdk)
{
    Json::Value body(Json::objectValue);
    body["tracking_number"] = "tracking &/+";
    body["review"] = std::string("caf\xc3\xa9\0note", 10);
    body["rating"] = 3.8;
    body["question"] = "Example?";
    body["logo_picture"] = "not-opened-local-file";
    body["logo_background_color"] = "#000000";
    body["extension"]["wide"] = std::numeric_limits<Json::UInt64>::max();
    body["extension"]["null"] = Json::Value();
    body["extension"]["duplicates"].append("same");
    body["extension"]["duplicates"].append("same");
    body["api_key"] = "body-only";
    const auto original = body;
    for (int op = 0; op < 8; ++op) {
        status = 200; response = replies[op];
        const auto before = transfers;
        CHECK(call(sdk, op, body, "id /?&+# caf\xc3\xa9") == 0 && transfers == before + 1 && body == original);
        CHECK(matches(op, "id%20%2F%3F%26%2B%23%20caf%C3%A9", original));
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp().isObject());
        if (op >= 1 && op <= 3) {
            CHECK(call(sdk, op, body, ".") == 0 && matches(op, "%2E", original));
            CHECK(call(sdk, op, body, "..") == 0 && matches(op, "%2E%2E", original));
            CHECK(call(sdk, op, body, "18446744073709551615") == 0 && matches(op, "18446744073709551615", original));
        }
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = Json::Value(Json::arrayValue);
    query["comments"] = "presence";
    query["end"] = "2020-12-30";
    query["member_ids"].append(Json::UInt64(18446744073709551615ULL));
    query["member_ids"].append(Json::Int64(5000000000LL));
    query["member_ids"].append(Json::Int64(5000000000LL));
    query["page"] = Json::UInt64(0);
    query["per_page"] = Json::UInt64(5000000000ULL);
    query["rating"].append(1); query["rating"].append(3);
    query["scientific"] = 1.0e20;
    query["start"] = "2020-01-01";
    query["text"] = "";
    query["tracking_number"] = "track &/+";
    query["x &"] = std::string("caf\xc3\xa9\0", 6);
    query["zflag"] = false;
    const auto saved = query;
    response = replies[4];
    auto before = transfers;
    CHECK(sdk.get_driver_reviews_v5(query) == 0 && transfers == before + 1 && query == saved);
    CHECK(matches(4, "", Json::Value(), "&comments=presence&end=2020-12-30&member_ids=18446744073709551615&member_ids=5000000000&member_ids=5000000000&page=0&per_page=5000000000&rating=1&rating=3&scientific=1e%2B20&start=2020-01-01&text=&tracking_number=track%20%26%2F%2B&x%20%26=caf%C3%A9%00&zflag=0"));
    CHECK(sdk.get_json_resp()["data"][0]["rating"].asDouble() == 3.6);
    CHECK(sdk.get_json_resp()["total"][0]["quantity"].asUInt64() == 5000000000ULL);
    CHECK(sdk.get_json_resp()["simple_pagination"]["next"] == "https://example.invalid/next");
    query = Json::Value(Json::objectValue);
    query["rating"] = Json::Value(Json::arrayValue);
    query["member_ids"] = Json::Value(Json::arrayValue);
    response = "{\"data\":[]}";
    CHECK(sdk.get_driver_reviews_v5(query) == 0 && matches(4));
    CHECK(sdk.get_driver_reviews_v5() == 0 && matches(4));
    query = Json::Value(Json::objectValue);
    query["rating"] = 4;
    query["member_id"] = Json::Int64(5000000000LL);
    query["page"] = Json::UInt64(18446744073709551615ULL);
    CHECK(sdk.get_driver_reviews_v5(query) == 0 && matches(4, "", Json::Value(), "&member_id=5000000000&page=18446744073709551615&rating=4"));
    response = R"({"data":{"rating_id":"enveloped","rating":3.8},"extension":null})";
    CHECK(sdk.get_driver_review_v5("id") == 0 && sdk.get_json_resp()["data"]["rating_id"] == "enveloped");
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"), Json::Value(Json::arrayValue)}) {
        for (int op : {0, 2, 3, 7}) CHECK(call(sdk, op, bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.get_driver_reviews_v5(bad) == CRoute4Me::ERR_PARAM_TP);
    }
    for (int op : {1, 2, 3, 5}) {
        CHECK(call(sdk, op, Json::Value(Json::objectValue), nullptr) == CRoute4Me::ERR_PARAM);
        CHECK(call(sdk, op, Json::Value(Json::objectValue), "") == CRoute4Me::ERR_PARAM);
        CHECK(call(sdk, op, Json::Value(Json::objectValue), "escape-failure") == CRoute4Me::ERR_CURL);
    }
    for (const char* field : {"page", "per_page"}) {
        for (const auto& bad : {Json::Value(-1), Json::Value(1.0), Json::Value(true), Json::Value("1")}) {
            Json::Value query(Json::objectValue); query[field] = bad;
            CHECK(sdk.get_driver_reviews_v5(query) == CRoute4Me::ERR_PARAM_TP);
        }
    }
    for (const auto& zero : {Json::Value(0), Json::Value(Json::UInt64(0))}) {
        Json::Value query(Json::objectValue); query["per_page"] = zero;
        CHECK(sdk.get_driver_reviews_v5(query) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const char* field : {"comments", "start", "end", "text", "tracking_number"}) {
        Json::Value query(Json::objectValue); query[field] = 1;
        CHECK(sdk.get_driver_reviews_v5(query) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const char* field : {"rating", "member_ids"}) {
        for (const auto& bad : {Json::Value(1), Json::Value("1"), Json::Value(true), Json::Value(Json::objectValue)}) {
            Json::Value query(Json::objectValue); query[field] = bad;
            if (field != std::string("rating") || bad.type() != Json::intValue)
                CHECK(sdk.get_driver_reviews_v5(query) == CRoute4Me::ERR_PARAM_TP);
            query[field] = Json::Value(Json::arrayValue); query[field].append(bad);
            if (bad.type() != Json::intValue) CHECK(sdk.get_driver_reviews_v5(query) == CRoute4Me::ERR_PARAM_TP);
        }
        Json::Value query(Json::objectValue); query[field].append(3.8);
        CHECK(sdk.get_driver_reviews_v5(query) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const auto& bad : {Json::Value(), Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
        Json::Value query(Json::objectValue); query["extension"] = bad;
        CHECK(sdk.get_driver_reviews_v5(query) == CRoute4Me::ERR_PARAM_TP);
    }
    Json::Value query(Json::objectValue); query["text"] = "escape-failure";
    CHECK(sdk.get_driver_reviews_v5(query) == CRoute4Me::ERR_CURL);
    query = Json::Value(Json::objectValue); query["member_id"] = "1";
    CHECK(sdk.get_driver_reviews_v5(query) == CRoute4Me::ERR_PARAM_TP);
    CRoute4Me missing(""), badKey("escape-failure");
    for (int op = 0; op < 8; ++op) {
        CHECK(call(missing, op) == CRoute4Me::ERR_PARAM);
        CHECK(call(badKey, op) == CRoute4Me::ERR_CURL);
    }
    CHECK(transfers == before && detached() && sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (int op = 0; op < 8; ++op) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{403, "{}", CRoute4Me::ERR_HTTP},
                Failure{406, R"({"status":false,"code":406,"messages":{"question":["You can configure the question only once."]}})", CRoute4Me::ERR_HTTP},
                Failure{503, replies[op], CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "[]", CRoute4Me::ERR_JSON}, Failure{200, "1", CRoute4Me::ERR_JSON},
                Failure{200, "{} trailing", CRoute4Me::ERR_JSON}, Failure{200, "{\"status\":true,\"status\":false}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"status\":1}", CRoute4Me::ERR_JSON}, Failure{200, "{\"status\":false,\"code\":406}", CRoute4Me::ERR_API},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = replies[op];
            CHECK(call(sdk, op) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call(sdk, op) == failure.error && transfers == before + 1 && detached());
            CHECK(sdk.get_raw_resp() == response);
        }
        status = 200;
        if (op == 4 || op == 5) {
            response = "{}";
            CHECK(call(sdk, op) == CRoute4Me::ERR_JSON && !sdk.get_json_resp().isMember("data"));
            response = op == 4 ? "{\"data\":{}}" : "{\"data\":[]}";
            CHECK(call(sdk, op) == CRoute4Me::ERR_JSON);
        }
        response = replies[op];
        transferResult = CURLE_RECV_ERROR;
        CHECK(call(sdk, op) == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK(call(sdk, op) == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        CHECK(call(sdk, op) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call(sdk, op) == 0 && matches(op));
    }
    Json::Value ids(Json::arrayValue); ids.append("one");
    status = 202; response.clear(); responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = replies[1];
    CHECK(sdk.get_driver_review_v5("id") == 0 && matches(1) && !sdk.get_json_resp().isMember("jobId"));
    status = 204; response.clear();
    CHECK(sdk.delete_customer_v5("id") == 0 && sdk.get_json_resp().isNull());
    status = 200; response = replies[5];
    CHECK(sdk.get_driver_review_settings_v5("id") == 0 && matches(5));
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_route_notes("route", "destination") == 0 && captured.headers.empty() && detached());
    status = 200; response = replies[6]; responseHeaders.clear();
    return sdk.get_driver_review_settings_by_member_v5() == 0 && matches(6);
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
