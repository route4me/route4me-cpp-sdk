#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/address-book/locations/types";

bool matches(const char* method, const std::string& path, const Json::Value& body = Json::Value())
{
    CHECK(captured.method == method && captured.url == base + path + "?api_key=key%26value");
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
    case 0: return sdk.get_location_types_v5();
    case 1: return sdk.get_location_type_v5(id);
    case 2: return sdk.create_location_type_v5(data);
    case 3: return sdk.update_location_type_v5(id, data);
    default: return sdk.delete_location_type_v5(id);
    }
}

bool requests(CRoute4Me& sdk)
{
    response = "{\"data\":[{\"location_type_id\":\"one\"}],\"meta\":{\"total\":5000000000},\"links\":{\"next\":\"https://example.invalid/next\"}}";
    const auto before = transfers;
    CHECK(sdk.get_location_types_v5() == 0 && transfers == before + 1 && matches("GET", ""));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["meta"]["total"].asInt64() == 5000000000LL);
    CHECK(sdk.get_json_resp()["links"]["next"] == "https://example.invalid/next");
    response = "{\"data\":[],\"meta\":{},\"links\":{}}";
    CHECK(sdk.get_location_types_v5() == 0 && sdk.get_json_resp()["data"].empty());

    const char* id = "type /&+? caf\xc3\xa9";
    const std::string encoded = "/type%20%2F%26%2B%3F%20caf%C3%A9";
    response = "{\"location_type_id\":\"one\",\"is_parent_type\":false,\"description\":null}";
    CHECK(sdk.get_location_type_v5(id) == 0 && matches("GET", encoded));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["description"].isNull());
    CHECK(sdk.get_location_type_v5(".") == 0 && matches("GET", "/%2E"));
    CHECK(sdk.get_location_type_v5("..") == 0 && matches("GET", "/%2E%2E"));

    Json::Value data(Json::objectValue);
    data["name"] = "Depot /&+? caf\xc3\xa9";
    data["description"] = Json::Value();
    data["is_parent_type"] = false;
    data["is_child_type"] = true;
    data["api_key"] = "body-only";
    data["extension"]["ids"].append(Json::UInt64(18446744073709551615ULL));
    data["extension"]["ids"].append(Json::UInt64(18446744073709551615ULL));
    data["extension"]["empty"] = "";
    const auto original = data;
    CHECK(sdk.create_location_type_v5(data) == 0 && data == original && matches("POST", "", original));
    CHECK(sdk.update_location_type_v5(id, data) == 0 && data == original && matches("PUT", encoded, original));
    response = "{\"status\":true,\"extra\":null}";
    CHECK(sdk.delete_location_type_v5(id) == 0 && matches("DELETE", encoded));
    CHECK(sdk.get_json_resp()["status"] == true && sdk.get_json_resp().isMember("extra"));
    response = "{\"status\":false}";
    CHECK(sdk.delete_location_type_v5(id) == CRoute4Me::ERR_API && sdk.get_json_resp()["status"] == false);
    CHECK(sdk.get_raw_resp() == response);
    for (const char* malformedStatus : {"{}", "[]", "{\"status\":null}", "{\"status\":1}", "{\"status\":\"true\"}"}) {
        response = malformedStatus;
        CHECK(sdk.delete_location_type_v5(id) == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response);
    }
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
    for (int operation : {2, 3}) {
        for (const auto& invalid : {Json::Value(), Json::Value("text"), Json::Value(1), Json::Value(true), Json::Value(Json::arrayValue)})
            CHECK(call(sdk, operation, "id", invalid) == CRoute4Me::ERR_PARAM_TP);
    }
    CRoute4Me badKey("escape-failure");
    for (int operation = 0; operation < 5; ++operation)
        CHECK(call(badKey, operation) == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (int operation = 0; operation < 5; ++operation) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{404, "{}", CRoute4Me::ERR_HTTP},
                Failure{406, "{}", CRoute4Me::ERR_HTTP}, Failure{500, "{}", CRoute4Me::ERR_HTTP},
                Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "not JSON", CRoute4Me::ERR_JSON},
                Failure{200, "{} trailing", CRoute4Me::ERR_JSON}, Failure{200, "{\"status\":true,\"status\":false}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = "{\"stale\":true,\"status\":true}";
            CHECK(call(sdk, operation) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call(sdk, operation) == failure.error && transfers == before + 1);
            CHECK(!sdk.get_json_resp().isMember("stale") && sdk.get_raw_resp() == response && detached());
        }
        status = 200; response = "{\"status\":true}";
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
    status = 200; response = "{\"data\":[]}";
    CHECK(sdk.get_location_types_v5() == 0 && matches("GET", "") && !sdk.get_json_resp().isMember("jobId"));
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_vehicles(2, 10) == 0 && sdk.get_json_resp()["legacy"] == true);
    CHECK(captured.method == "GET" && captured.headers.empty() && captured.payload.empty() && detached());
    responseHeaders.clear(); status = 200; response = "{\"status\":true}";
    return sdk.delete_location_type_v5("id") == 0 && matches("DELETE", "/id");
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
