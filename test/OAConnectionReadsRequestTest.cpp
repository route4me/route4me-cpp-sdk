#include "SimulatedCurl.h"
#include <iostream>
#include <limits>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "OA connection read check failed at line " << __LINE__ << ": " << #expr << '\n'; return false; } } while (false)

class ConnectionClient : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    const std::string& raw_response_ref() const { return m_raw_resp; }
};

const char* collection = R"({"data":[{"id":"one"},{"id":"one"}],"metadata":{"wide":18446744073709551615},"extension":[null,false]})";
const char* single = R"({"data":{"id":"one","nested":[null,false]},"metadata":"opaque","extension":null})";

int read(CRoute4Me& sdk, bool item)
{
    return item ? sdk.get_oa_participant_telematics_connection("participant", "connection") : sdk.get_oa_telematics_connections();
}

bool matches(const std::string& path, const std::string& query = "")
{
    CHECK(captured.url == "https://oa.route4me.com/api/v1/user/" + path + "?api_key=key%26value" + query);
    CHECK(captured.method == "GET" && captured.payload.empty());
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    return !usedVerbose && !usedHeaderCallback && !usedMime && detached();
}

bool requestsAndAliases(ConnectionClient& sdk)
{
    response = collection;
    auto before = transfers;
    CHECK(sdk.get_oa_telematics_connections() == 0 && transfers == before + 1 && matches("telematics-connections"));
    CHECK(sdk.get_raw_resp() == collection && sdk.get_json_resp()["data"][0] == sdk.get_json_resp()["data"][1]);
    CHECK(sdk.get_json_resp()["metadata"]["wide"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
    CHECK(sdk.get_json_resp()["extension"][0].isNull() && sdk.get_json_resp()["extension"][1] == false);
    Json::Value pagination(Json::objectValue);
    pagination["offset"] = std::numeric_limits<Json::Int64>::min();
    pagination["limit"] = std::numeric_limits<Json::UInt64>::max();
    const Json::Value original(pagination);
    CHECK(sdk.get_oa_telematics_connections(pagination) == 0 && pagination == original);
    CHECK(matches("telematics-connections", "&limit=18446744073709551615&offset=-9223372036854775808"));
    pagination["offset"] = 0; pagination["limit"] = -1;
    CHECK(sdk.get_oa_telematics_connections(pagination) == 0 && matches("telematics-connections", "&limit=-1&offset=0"));
    pagination["offset"] = std::numeric_limits<Json::UInt64>::max(); pagination["limit"] = 0;
    CHECK(sdk.get_oa_telematics_connections(pagination) == 0 && matches("telematics-connections", "&limit=0&offset=18446744073709551615"));
    response = "{\"data\":[],\"metadata\":[null]}";
    CHECK(sdk.get_oa_telematics_connections() == 0 && sdk.get_json_resp()["metadata"].isArray());

    response = single; before = transfers;
    CHECK(read(sdk, true) == 0 && transfers == before + 1 && matches("participants/participant/telematics-connection/connection"));
    CHECK(sdk.get_raw_resp() == single && sdk.get_json_resp()["data"]["nested"][1] == false);
    CHECK(sdk.get_json_resp()["metadata"] == "opaque" && sdk.get_json_resp().isMember("extension"));
    for (const auto& id : {std::pair{"0001", "0001"}, std::pair{".", "%2E"}, std::pair{"..", "%2E%2E"},
            std::pair{"a /&+?#%", "a%20%2F%26%2B%3F%23%25"}, std::pair{"caf\xc3\xa9", "caf%C3%A9"}}) {
        CHECK(sdk.get_oa_participant_telematics_connection(id.first, id.first) == 0);
        CHECK(matches("participants/" + std::string(id.second) + "/telematics-connection/" + id.second));
    }
    CHECK(sdk.get_oa_participant_telematics_connection(std::string("p\0x", 3), std::string("c\0y", 3)) == 0);
    CHECK(matches("participants/p%00x/telematics-connection/c%00y"));

    // Both identifiers can alias the protected raw buffer, whose public getter returns a copy.
    response = "prior /&+";
    CHECK(sdk.export_tracking_history_v5(Json::Value(Json::objectValue)) == 0);
    const std::string& prior = sdk.raw_response_ref();
    response = single;
    CHECK(sdk.get_oa_participant_telematics_connection(prior, prior) == 0);
    CHECK(matches("participants/prior%20%2F%26%2B/telematics-connection/prior%20%2F%26%2B"));
    before = transfers;
    CHECK(sdk.get_oa_participant_telematics_connection("", "id") == CRoute4Me::ERR_PARAM && transfers == before);
    CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    response = "{\"limit\":18446744073709551615,\"offset\":-2}";
    CHECK(sdk.get_subusers() == 0);
    response = collection;
    CHECK(sdk.get_oa_telematics_connections(sdk.get_json_resp()) == 0);
    CHECK(matches("telematics-connections", "&limit=18446744073709551615&offset=-2"));
    response = "{\"page\":{\"offset\":0}}";
    CHECK(sdk.get_subusers() == 0);
    response = collection;
    CHECK(sdk.get_oa_telematics_connections(sdk.get_json_resp()["page"]) == 0);
    return matches("telematics-connections", "&offset=0");
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (const auto& invalid : {Json::Value(), Json::Value(true), Json::Value(1), Json::Value("page"), Json::Value(Json::arrayValue)})
        CHECK(sdk.get_oa_telematics_connections(invalid) == CRoute4Me::ERR_PARAM_TP);
    CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    for (const char* field : {"offset", "limit"}) {
        for (const auto& invalid : {Json::Value(), Json::Value(true), Json::Value(1.0), Json::Value("1"),
                Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
            Json::Value page(Json::objectValue); page[field] = invalid;
            CHECK(sdk.get_oa_telematics_connections(page) == CRoute4Me::ERR_PARAM_TP && page[field] == invalid);
        }
    }
    for (const char* field : {"page", "api_key", "api_token"}) {
        Json::Value page(Json::objectValue); page[field] = "caller";
        CHECK(sdk.get_oa_telematics_connections(page) == CRoute4Me::ERR_PARAM && page[field] == "caller");
    }
    CHECK(sdk.get_oa_participant_telematics_connection("", "id") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_oa_participant_telematics_connection("id", "") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_oa_participant_telematics_connection("escape-failure", "id") == CRoute4Me::ERR_CURL);
    CHECK(sdk.get_oa_participant_telematics_connection("id", "escape-failure") == CRoute4Me::ERR_CURL);
    CRoute4Me noKey(""), badKey("escape-failure");
    for (bool item : {false, true}) {
        CHECK(read(noKey, item) == CRoute4Me::ERR_PARAM);
        CHECK(read(badKey, item) == CRoute4Me::ERR_CURL);
    }
    return transfers == before && sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull() && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (bool item : {false, true}) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{403, "denied", CRoute4Me::ERR_HTTP}, Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "{\"data\":[],\"data\":[]}", CRoute4Me::ERR_JSON},
                Failure{200, "true", CRoute4Me::ERR_JSON}, Failure{200, "{}", CRoute4Me::ERR_JSON},
                Failure{200, item ? "{\"data\":[]}" : "{\"data\":{}}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"],\"detail\":\"retained\"}", CRoute4Me::ERR_API}}) {
            status = 200; response = item ? single : collection;
            CHECK(read(sdk, item) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(read(sdk, item) == failure.error && sdk.get_err_code() == failure.error && transfers == before + 1);
            CHECK(sdk.get_raw_resp() == response && !usedVerbose && detached());
            CHECK(!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("metadata"));
        }
        CHECK(sdk.get_json_resp()["detail"] == "retained");
        status = 200; response = item ? single : collection; transferResult = CURLE_RECV_ERROR;
        CHECK(read(sdk, item) == CRoute4Me::ERR_CURL_RESP && !usedVerbose && detached());
        transferResult = CURLE_OK;
        CHECK(read(sdk, item) == 0 && !usedVerbose && detached());
    }
    response = "false";
    CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
    CHECK(sdk.get_oa_telematics_connections(Json::Value()) == CRoute4Me::ERR_PARAM_TP);
    CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    // Existing gateway requests keep their token-only URLs, normal status handling and trace setting.
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_telematics_gateway_connections("token&value") == 0 && usedVerbose && detached());
    CHECK(captured.url == "https://production-api-telematics.route4me.com/api/connections?api_token=token%26value");
    CHECK(sdk.get_telematics_connection("token&value", "connection /+") == 0 && usedVerbose && detached());
    CHECK(captured.url == "https://api.route4me.com/api.v4/telematics/connections.php?api_token=token%26value&connection_token=connection%20%2F%2B");
    CHECK(sdk.get_json_resp()["legacy"] == true);
    status = 200; response = single;
    return read(sdk, true) == 0 && matches("participants/participant/telematics-connection/connection");
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        ConnectionClient sdk("key&value", true);
        passed = requestsAndAliases(sdk) && validation(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
