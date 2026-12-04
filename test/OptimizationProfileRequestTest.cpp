#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/optimization-profiles";

Json::Value entityBody()
{
    Json::Value body(Json::objectValue), item(Json::objectValue);
    item["id"] = "00000000-0000-0000-0000-000000000001";
    body["items"].append(item);
    return body;
}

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

int call(CRoute4Me& sdk, int operation, const char* id = "id", const Json::Value& data = entityBody())
{
    switch (operation) {
    case 0: return sdk.get_optimization_profiles_v5();
    case 1: return sdk.get_optimization_profile_v5(id);
    case 2: return sdk.create_optimization_profile_v5(data);
    case 3: return sdk.update_optimization_profile_v5(id, data);
    case 4: return sdk.delete_optimization_profile_v5(id);
    case 5: return sdk.save_optimization_profile_entities_v5(data);
    default: return sdk.delete_optimization_profile_entities_v5(data);
    }
}

bool requests(CRoute4Me& sdk)
{
    response = "{\"items\":[{\"id\":\"one\",\"profile_name\":\"One\"}],\"extension\":null}";
    auto before = transfers;
    CHECK(sdk.get_optimization_profiles_v5() == 0 && transfers == before + 1 && matches("GET", "/data-list"));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["items"][0]["id"] == "one");
    response = "{\"items\":[]}";
    CHECK(sdk.get_optimization_profiles_v5() == 0 && sdk.get_json_resp()["items"].empty());

    const char* id = "profile /&+? caf\xc3\xa9";
    const std::string encoded = "/profile%20%2F%26%2B%3F%20caf%C3%A9";
    response = "{\"data\":{\"id\":\"one\",\"is_default\":false},\"extension\":null}";
    CHECK(sdk.get_optimization_profile_v5(id) == 0 && matches("GET", encoded));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["data"]["is_default"] == false);
    CHECK(sdk.get_optimization_profile_v5(".") == 0 && matches("GET", "/%2E"));
    CHECK(sdk.get_optimization_profile_v5("..") == 0 && matches("GET", "/%2E%2E"));

    Json::Value data(Json::objectValue);
    data["profile_name"] = "Depot /&+? caf\xc3\xa9";
    data["is_default"] = false;
    data["avoid_highways"] = true;
    data["driver_id"] = Json::Int64(5000000000LL);
    data["api_key"] = "body-only";
    data["extension"]["ids"].append(Json::UInt64(18446744073709551615ULL));
    data["extension"]["ids"].append(Json::UInt64(18446744073709551615ULL));
    data["extension"]["empty"] = "";
    data["extension"]["null"] = Json::Value();
    const auto original = data;
    CHECK(sdk.create_optimization_profile_v5(data) == 0 && data == original && matches("POST", "", original));
    CHECK(sdk.update_optimization_profile_v5(id, data) == 0 && data == original && matches("PUT", encoded, original));

    auto entities = entityBody();
    entities["items"][0]["guid"] = "eaa";
    Json::Value part(Json::objectValue);
    part["guid"] = "pav";
    part["data"]["append_date_to_route_name"] = true;
    part["config"]["extension"] = data["extension"];
    entities["items"][0]["parts"].append(part);
    entities["items"].append(entities["items"][0]);
    entities["extension"] = Json::Value();
    const auto saved = entities;
    response = "{\"items\":[{\"id\":\"one\",\"parts\":[]}],\"extension\":null}";
    before = transfers;
    CHECK(sdk.save_optimization_profile_entities_v5(entities) == 0 && transfers == before + 1);
    CHECK(entities == saved && matches("POST", "/save-entities", saved));
    CHECK(sdk.get_json_resp()["items"][0]["parts"].isArray() && sdk.get_raw_resp() == response);
    auto removed = entityBody();
    const auto removedOriginal = removed;
    CHECK(sdk.delete_optimization_profile_entities_v5(removed) == 0 && removed == removedOriginal);
    CHECK(matches("POST", "/delete-entities", removedOriginal) && sdk.get_json_resp()["items"].isArray());

    response = "{\"status\":true,\"extra\":null}";
    CHECK(sdk.delete_optimization_profile_v5(id) == 0 && matches("DELETE", encoded));
    CHECK(sdk.get_json_resp()["status"] == true && sdk.get_json_resp().isMember("extra"));
    response = "{\"status\":false,\"message\":\"kept\"}";
    CHECK(sdk.delete_optimization_profile_v5(id) == CRoute4Me::ERR_API && sdk.get_raw_resp() == response);
    CHECK(sdk.get_json_resp()["message"] == "kept");
    for (const char* bad : {"{}", "[]", "{\"status\":null}", "{\"status\":1}", "{\"status\":\"true\"}"}) {
        response = bad;
        CHECK(sdk.delete_optimization_profile_v5(id) == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response);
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
    for (int operation : {2, 3, 5, 6}) {
        for (const auto& bad : {Json::Value(), Json::Value("text"), Json::Value(1), Json::Value(true), Json::Value(Json::arrayValue)})
            CHECK(call(sdk, operation, "id", bad) == CRoute4Me::ERR_PARAM_TP);
    }
    for (int operation : {5, 6}) {
        Json::Value bad(Json::objectValue);
        CHECK(call(sdk, operation, "id", bad) == CRoute4Me::ERR_PARAM);
        bad["items"] = Json::Value(Json::arrayValue);
        CHECK(call(sdk, operation, "id", bad) == CRoute4Me::ERR_PARAM);
        for (const auto& item : {Json::Value(), Json::Value("id"), Json::Value(1), Json::Value(true), Json::Value(Json::objectValue)}) {
            bad["items"] = item;
            CHECK(call(sdk, operation, "id", bad) == CRoute4Me::ERR_PARAM_TP);
        }
        bad = entityBody();
        bad["items"].append("not an object");
        CHECK(call(sdk, operation, "id", bad) == CRoute4Me::ERR_PARAM_TP);
    }
    CRoute4Me badKey("escape-failure");
    for (int operation = 0; operation < 7; ++operation)
        CHECK(call(badKey, operation) == CRoute4Me::ERR_CURL);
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
    status = 200; response = "{\"items\":[]}";
    CHECK(sdk.get_optimization_profiles_v5() == 0 && matches("GET", "/data-list"));
    CHECK(!sdk.get_json_resp().isMember("jobId"));
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_vehicles(2, 10) == 0 && sdk.get_json_resp()["legacy"] == true);
    CHECK(captured.method == "GET" && captured.headers.empty() && captured.payload.empty() && detached());
    responseHeaders.clear(); status = 200; response = "{\"status\":true}";
    return sdk.delete_optimization_profile_v5("id") == 0 && matches("DELETE", "/id");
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
