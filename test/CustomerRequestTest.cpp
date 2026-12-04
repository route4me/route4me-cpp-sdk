#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "Customer check failed at line " << __LINE__ << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/customers";

bool matches(const char* method, const std::string& path, const Json::Value& body = Json::Value())
{
    CHECK(captured.method == method && captured.url == base + path + "?api_key=key%26value");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    if (body.isNull()) return captured.payload.empty();
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value decoded;
    std::string errors;
    std::istringstream input(captured.payload);
    return Json::parseFromStream(reader, input, &decoded, &errors) && decoded == body;
}

bool requests(CRoute4Me& sdk)
{
    Json::Value body(Json::objectValue);
    body["name"] = "Caf\xc3\xa9 & + /";
    body["external_id"] = "0005000000000";
    body["status"] = 0;
    body["contacts"][0]["value"] = "example@example.invalid";
    body["addresses"][0]["coordinates"]["lat"] = -33.25;
    body["addresses"][0]["coordinates"]["lng"] = 151.5;
    body["facility_ids"].append("same");
    body["facility_ids"].append("same");
    body["extension"]["null"] = Json::Value();
    body["extension"]["flag"] = false;
    body["extension"]["wide"] = std::numeric_limits<Json::UInt64>::max();
    body["api_key"] = "body-only";
    const auto original = body;
    status = 201;
    response = R"({"customer_id":"new","root_member_id":5000000000,"name":"Example","status":0,"contacts":[],"extension":null})";
    auto before = transfers;
    CHECK(sdk.create_customer_v5(body) == 0 && transfers == before + 1 && matches("POST", "", original) && body == original);
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["root_member_id"].asUInt64() == 5000000000ULL);
    CHECK(sdk.get_json_resp()["status"] == 0 && sdk.get_json_resp().isMember("extension"));
    status = 200;
    response = R"({"customer_id":"id","status":0,"customer_location_count":3,"accountable_person_first_name":"Example","extension":{"null":null}})";
    for (const auto& id : {std::pair{"id", "/id"}, std::pair{"id /&+?#", "/id%20%2F%26%2B%3F%23"},
            std::pair{".", "/%2E"}, std::pair{"..", "/%2E%2E"}, std::pair{"caf\xc3\xa9", "/caf%C3%A9"}}) {
        before = transfers;
        CHECK(sdk.get_customer_v5(id.first) == 0 && matches("GET", id.second));
        CHECK(sdk.get_json_resp()["customer_location_count"] == 3 && sdk.get_raw_resp() == response);
        CHECK(sdk.update_customer_v5(id.first, body) == 0 && matches("PUT", id.second, original) && body == original);
        const auto savedResponse = response;
        status = 204; response.clear();
        CHECK(sdk.delete_customer_v5(id.first) == 0 && matches("DELETE", id.second));
        CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull() && transfers == before + 3);
        status = 200; response = savedResponse;
    }
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    const Json::Value object(Json::objectValue);
    for (const auto& invalid : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"), Json::Value(Json::arrayValue)}) {
        CHECK(sdk.create_customer_v5(invalid) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.update_customer_v5("id", invalid) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const char* id : {static_cast<const char*>(nullptr), ""}) {
        CHECK(sdk.get_customer_v5(id) == CRoute4Me::ERR_PARAM);
        CHECK(sdk.update_customer_v5(id, object) == CRoute4Me::ERR_PARAM);
        CHECK(sdk.delete_customer_v5(id) == CRoute4Me::ERR_PARAM);
    }
    CHECK(sdk.get_customer_v5("escape-failure") == CRoute4Me::ERR_CURL);
    CHECK(sdk.update_customer_v5("escape-failure", object) == CRoute4Me::ERR_CURL);
    CHECK(sdk.delete_customer_v5("escape-failure") == CRoute4Me::ERR_CURL);
    CRoute4Me missingKey(""), badKey("escape-failure");
    CHECK(missingKey.create_customer_v5(object) == CRoute4Me::ERR_PARAM && missingKey.delete_customer_v5("id") == CRoute4Me::ERR_PARAM);
    CHECK(badKey.create_customer_v5(object) == CRoute4Me::ERR_CURL && badKey.delete_customer_v5("id") == CRoute4Me::ERR_CURL);
    return transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    for (int operation = 0; operation < 4; ++operation) {
        auto call = [&] {
            if (operation == 0) return sdk.create_customer_v5(object);
            if (operation == 1) return sdk.get_customer_v5("id");
            if (operation == 2) return sdk.update_customer_v5("id", object);
            return sdk.delete_customer_v5("id");
        };
        const bool deletion = operation == 3;
        auto successfulResponse = [&] { status = deletion ? 204 : 200; response = deletion ? "" : "{\"stale\":true}"; };
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{404, "{}", CRoute4Me::ERR_HTTP},
                Failure{406, "{}", CRoute4Me::ERR_HTTP}, Failure{500, "{}", CRoute4Me::ERR_HTTP},
                Failure{200, "", deletion ? CRoute4Me::ERR_HTTP : CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", deletion ? CRoute4Me::ERR_HTTP : CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "[", deletion ? CRoute4Me::ERR_HTTP : CRoute4Me::ERR_JSON},
                Failure{200, "{} trailing", deletion ? CRoute4Me::ERR_HTTP : CRoute4Me::ERR_JSON},
                Failure{200, "{\"name\":1,\"name\":2}", deletion ? CRoute4Me::ERR_HTTP : CRoute4Me::ERR_JSON},
                Failure{200, "[]", deletion ? CRoute4Me::ERR_HTTP : CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", deletion ? CRoute4Me::ERR_HTTP : CRoute4Me::ERR_API}}) {
            successfulResponse(); CHECK(call() == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call() == failure.error && transfers == before + 1 && detached());
            CHECK(sdk.get_raw_resp() == response && (!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("stale")));
        }
        successfulResponse();
        transferResult = CURLE_RECV_ERROR;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call() == 0 && detached());
    }
    status = 204; response = "{}";
    CHECK(sdk.delete_customer_v5("id") == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response && sdk.get_json_resp().isNull());
    status = 200; response = R"({"status":true})";
    CHECK(sdk.delete_customer_v5("id") == CRoute4Me::ERR_HTTP);
    status = 201; response.clear();
    CHECK(sdk.delete_customer_v5("id") == CRoute4Me::ERR_HTTP);

    Json::Value ids(Json::arrayValue); ids.append("synthetic");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: old\r\nLocation: old\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 204;
    CHECK(sdk.delete_customer_v5("id") == 0 && matches("DELETE", "/id") && sdk.get_json_resp().isNull());
    CHECK(sdk.get_customer_v5("id") == CRoute4Me::ERR_CURL_EMPTY);
    CHECK(sdk.get_customers_list_v5(object) == CRoute4Me::ERR_CURL_EMPTY);
    CHECK(sdk.get_subusers() == CRoute4Me::ERR_CURL_EMPTY && captured.headers.empty());
    status = 200; response = R"({"data":[],"meta":{"total":0}})";
    CHECK(sdk.get_customers_list_v5(object) == 0 && matches("POST", "/list", object));
    response = R"({"customer_id":"id","status":0})";
    CHECK(sdk.get_customer_v5("id") == 0 && matches("GET", "/id"));
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/user.php?api_key=key%26value");
    responseHeaders.clear(); status = 204; response.clear();
    return sdk.delete_customer_v5("id") == 0 && matches("DELETE", "/id");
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
