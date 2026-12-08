#include "SimulatedCurl.h"
#include <iostream>
#include <limits>
#include <sstream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "OA participant connection write check failed at line " << __LINE__ << '\n'; return false; } } while (false)
class ConnectionClient : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    const std::string& raw_response_ref() const { return m_raw_resp; }
};
const char* reply = R"({"data":{"id":"retained","extension":[null,false]},"metadata":{"wide":18446744073709551615},"extra":null})";

Json::Value nameBody(const std::string& name)
{
    Json::Value result(Json::objectValue); result["name"] = name; return result;
}

int write(CRoute4Me& sdk, bool rename)
{
    return rename ? sdk.rename_oa_participant_telematics_connection("participant", "connection", "new name") :
        sdk.create_oa_participant_telematics_connection("participant", Json::Value(Json::objectValue));
}

bool matches(bool rename, const Json::Value& expected, const std::string& participant = "participant",
             const std::string& connection = "connection")
{
    std::string url = "https://oa.route4me.com/api/v1/user/participants/" + participant + "/telematics-connection";
    if (rename) url += "/" + connection;
    CHECK(captured.url == url + "?api_key=key%26value" && captured.method == (rename ? "PUT" : "POST"));
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    Json::Value sent;
    std::string errors;
    std::istringstream input(captured.payload);
    CHECK(Json::parseFromStream(Json::CharReaderBuilder(), input, &sent, &errors) && sent == expected);
    return !usedVerbose && !usedHeaderCallback && !usedMime && detached();
}

bool requestsAndAliases(ConnectionClient& sdk)
{
    Json::Value fields(Json::objectValue);
    fields["api_key"] = "synthetic-connection-key";
    fields["extension"]["minimum"] = std::numeric_limits<Json::Int64>::min();
    fields["extension"]["maximum"] = std::numeric_limits<Json::UInt64>::max();
    fields["extension"]["flag"] = false; fields["extension"]["optional"] = Json::Value();
    const Json::Value original(fields), empty(Json::objectValue);
    response = reply; status = 201;
    auto before = transfers;
    CHECK(sdk.create_oa_participant_telematics_connection("0001 /&+?#%", fields) == 0 && transfers == before + 1);
    CHECK(fields == original && matches(false, original, "0001%20%2F%26%2B%3F%23%25"));
    CHECK(sdk.get_raw_resp() == reply && sdk.get_json_resp()["data"]["extension"][0].isNull());
    CHECK(sdk.get_json_resp()["metadata"]["wide"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
    CHECK(sdk.get_json_resp().isMember("extra"));
    CHECK(sdk.create_oa_participant_telematics_connection("participant", empty) == 0 && matches(false, empty));
    status = 200;
    for (const auto& id : {std::pair{".", "%2E"}, std::pair{"..", "%2E%2E"}, std::pair{"caf\xc3\xa9 /+", "caf%C3%A9%20%2F%2B"}}) {
        CHECK(sdk.create_oa_participant_telematics_connection(id.first, empty) == 0 && matches(false, empty, id.second));
        before = transfers;
        CHECK(sdk.rename_oa_participant_telematics_connection(id.first, id.first, "") == 0 && transfers == before + 1);
        CHECK(matches(true, nameBody(""), id.second, id.second));
    }
    const std::string binaryName("new\0name", 8);
    CHECK(sdk.rename_oa_participant_telematics_connection(std::string("p\0x", 3), "c /&?", binaryName) == 0);
    CHECK(matches(true, nameBody(binaryName), "p%00x", "c%20%2F%26%3F") && sdk.get_raw_resp() == reply);

    // Create can use both the raw response as its ID and parsed response as its fields.
    response = "{\"flag\":false}";
    CHECK(sdk.get_subusers() == 0);
    const Json::Value expected(sdk.get_json_resp());
    response = reply;
    CHECK(sdk.create_oa_participant_telematics_connection(sdk.raw_response_ref(), sdk.get_json_resp()) == 0);
    CHECK(matches(false, expected, "%7B%22flag%22%3Afalse%7D"));
    response = "{\"fields\":{\"flag\":false}}";
    CHECK(sdk.get_subusers() == 0);
    const Json::Value child(sdk.get_json_resp()["fields"]);
    response = reply;
    CHECK(sdk.create_oa_participant_telematics_connection(sdk.raw_response_ref(), sdk.get_json_resp()["fields"]) == 0);
    CHECK(matches(false, child, "%7B%22fields%22%3A%7B%22flag%22%3Afalse%7D%7D"));
    response = "prior /&+";
    CHECK(sdk.export_tracking_history_v5(empty) == 0);
    const std::string& prior = sdk.raw_response_ref();
    const Json::Value renamed = nameBody(prior);
    response = reply;
    CHECK(sdk.rename_oa_participant_telematics_connection(prior, prior, prior) == 0);
    return matches(true, renamed, "prior%20%2F%26%2B", "prior%20%2F%26%2B");
}

bool validation(CRoute4Me& sdk)
{
    const Json::Value empty(Json::objectValue);
    const auto before = transfers;
    for (const auto& invalid : {Json::Value(), Json::Value(true), Json::Value(1), Json::Value("fields"), Json::Value(Json::arrayValue)})
        CHECK(sdk.create_oa_participant_telematics_connection("id", invalid) == CRoute4Me::ERR_PARAM_TP);
    CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    CHECK(sdk.create_oa_participant_telematics_connection("", empty) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.rename_oa_participant_telematics_connection("", "id", "") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.rename_oa_participant_telematics_connection("id", "", "") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.create_oa_participant_telematics_connection("escape-failure", empty) == CRoute4Me::ERR_CURL);
    CHECK(sdk.rename_oa_participant_telematics_connection("id", "escape-failure", "") == CRoute4Me::ERR_CURL);
    CRoute4Me noKey("");
    CHECK(write(noKey, false) == CRoute4Me::ERR_PARAM && write(noKey, true) == CRoute4Me::ERR_PARAM);
    return transfers == before && detached();
}

bool matchesDelete(const std::string& participant = "participant", const std::string& connection = "connection")
{
    CHECK(captured.method == "DELETE" && captured.payload.empty());
    CHECK(captured.url == "https://oa.route4me.com/api/v1/user/participants/" + participant +
        "/telematics-connection/" + connection + "?api_key=key%26value");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    return !usedVerbose && !usedHeaderCallback && !usedMime && detached();
}

bool deletion(ConnectionClient& sdk)
{
    const char* removed = "{\"data\":null,\"metadata\":{\"extension\":[null,false]},\"extra\":true}";
    response = removed;
    auto before = transfers;
    CHECK(sdk.delete_oa_participant_telematics_connection("p /&+", "c /&+") == 0 && transfers == before + 1);
    CHECK(matchesDelete("p%20%2F%26%2B", "c%20%2F%26%2B") && sdk.get_raw_resp() == removed);
    CHECK(sdk.get_json_resp().isMember("data") && sdk.get_json_resp()["data"].isNull());
    CHECK(sdk.get_json_resp()["metadata"]["extension"][1] == false && sdk.get_json_resp()["extra"] == true);
    CHECK(sdk.delete_oa_participant_telematics_connection(".", "..") == 0 && matchesDelete("%2E", "%2E%2E"));
    before = transfers;
    CHECK(sdk.delete_oa_participant_telematics_connection("", "id") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    CHECK(sdk.delete_oa_participant_telematics_connection("id", "") == CRoute4Me::ERR_PARAM);
    CRoute4Me noKey("");
    CHECK(noKey.delete_oa_participant_telematics_connection("p", "c") == CRoute4Me::ERR_PARAM && transfers == before);
    response = "prior /&+";
    CHECK(sdk.export_tracking_history_v5(Json::Value(Json::objectValue)) == 0);
    const std::string& prior = sdk.raw_response_ref();
    response = removed;
    CHECK(sdk.delete_oa_participant_telematics_connection(prior, prior) == 0 && matchesDelete("prior%20%2F%26%2B", "prior%20%2F%26%2B"));

    struct Failure { long http; const char* body; int error; };
    for (const auto& failure : {Failure{200, "{\"metadata\":{}}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"data\":[]}", CRoute4Me::ERR_JSON}, Failure{200, "{\"data\":{}}", CRoute4Me::ERR_JSON},
            Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{307, "redirect", CRoute4Me::ERR_HTTP},
            Failure{403, "{\"error\":\"synthetic denial\",\"details\":{}}", CRoute4Me::ERR_HTTP},
            Failure{200, "{\"error\":\"synthetic denial\",\"code\":\"denied\",\"details\":{\"retained\":true}}", CRoute4Me::ERR_API}}) {
        status = 200; response = removed;
        CHECK(sdk.delete_oa_participant_telematics_connection("participant", "connection") == 0);
        status = failure.http; response = failure.body;
        redirectUrl = "https://oa.route4me.com/api/v1/user/redirect-target";
        before = transfers;
        CHECK(sdk.delete_oa_participant_telematics_connection("participant", "connection") == failure.error && transfers == before + 1);
        CHECK(matchesDelete() && sdk.get_raw_resp() == response && !sdk.get_json_resp().isMember("extra"));
    }
    CHECK(sdk.get_json_resp()["error"] == "synthetic denial" && sdk.get_json_resp()["details"]["retained"] == true);
    redirectUrl.clear(); status = 200; response = reply;
    return write(sdk, false) == 0 && matches(false, Json::Value(Json::objectValue));
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (bool rename : {false, true}) {
        const Json::Value expected = rename ? nameBody("new name") : Json::Value(Json::objectValue);
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{307, "redirect", CRoute4Me::ERR_HTTP}, Failure{403, "denied", CRoute4Me::ERR_HTTP},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "{", CRoute4Me::ERR_JSON},
                Failure{200, "{\"data\":[]}", CRoute4Me::ERR_JSON}, Failure{200, "{\"data\":{},\"data\":{}}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"],\"detail\":\"retained\"}", CRoute4Me::ERR_API}}) {
            status = 200; response = reply;
            CHECK(write(sdk, rename) == 0);
            status = failure.http; response = failure.body;
            redirectUrl = "https://oa.route4me.com/api/v1/user/redirect-target";
            const auto before = transfers;
            CHECK(write(sdk, rename) == failure.error && transfers == before + 1 && matches(rename, expected));
            CHECK(sdk.get_raw_resp() == response && (!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("metadata")));
        }
        CHECK(sdk.get_json_resp()["detail"] == "retained");
    }
    redirectUrl.clear(); status = 200; response = reply; transferResult = CURLE_RECV_ERROR;
    const auto before = transfers;
    CHECK(write(sdk, true) == CRoute4Me::ERR_CURL_RESP && transfers == before + 1 && matches(true, nameBody("new name")));
    CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    transferResult = CURLE_OK;
    CHECK(write(sdk, true) == 0);
    response = "false";
    CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
    CHECK(sdk.rename_oa_participant_telematics_connection("", "id", "") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_subusers() == 0 && usedVerbose && detached() && sdk.get_json_resp()["legacy"] == true);
    CHECK(captured.method == "GET" && captured.payload.empty() && captured.headers.empty());
    status = 200; response = reply;
    return write(sdk, false) == 0 && matches(false, Json::Value(Json::objectValue));
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        ConnectionClient sdk("key&value", true);
        passed = requestsAndAliases(sdk) && validation(sdk) && deletion(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
