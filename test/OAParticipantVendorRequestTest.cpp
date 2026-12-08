#include "SimulatedCurl.h"
#include <iostream>
#include <limits>
#include <sstream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "OA account write check failed at line " << __LINE__ << '\n'; return false; } } while (false)
class AccountClient : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    const std::string& raw_response_ref() const { return m_raw_resp; }
};
const char* reply = R"({"data":{"id":"retained","extension":[null,false]},"metadata":{"wide":18446744073709551615},"extra":null})";

int write(CRoute4Me& sdk, unsigned operation, const Json::Value& fields, const std::string& id = "id")
{
    switch (operation) {
    case 0: return sdk.create_oa_participant(fields);
    case 1: return sdk.update_oa_participant(id, fields);
    case 2: return sdk.create_oa_user_vendor(fields);
    default: return sdk.update_oa_user_vendor(id, fields);
    }
}

bool matchesRequest(const char* method, const std::string& path, const Json::Value& fields)
{
    CHECK(captured.method == method);
    CHECK(captured.url == "https://oa.route4me.com/api/v1/user/" + path + "?api_key=key%26value");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    Json::Value sent;
    std::string errors;
    std::istringstream input(captured.payload);
    CHECK(Json::parseFromStream(Json::CharReaderBuilder(), input, &sent, &errors) && sent == fields);
    return !usedVerbose && !usedHeaderCallback && !usedMime && detached();
}

bool matches(unsigned operation, const Json::Value& fields, const std::string& encoded = "id")
{
    std::string path = operation < 2 ? "participants" : "vendors";
    if (operation % 2) path += "/" + encoded;
    return matchesRequest(operation % 2 ? "PUT" : "POST", path, fields);
}

bool adminAndAffiliateWrites(CRoute4Me& sdk)
{
    const auto before = transfers;
    Json::Value admin(Json::objectValue);
    admin["first_name"] = "Offline";
    admin["email"] = "admin@example.invalid";
    response = reply;
    status = 201;
    CHECK(sdk.create_oa_user_admin(admin) == 0 && matchesRequest("POST", "admins", admin));

    // The published update example also uses fields omitted by the admin payload schema.
    Json::Value changes(Json::objectValue);
    changes["is_active"] = false;
    changes["locale"] = "en";
    changes["timezone"] = "UTC";
    status = 200;
    CHECK(sdk.update_oa_user_admin("001 /+", changes) == 0 && matchesRequest("PUT", "admins/001%20%2F%2B", changes));

    Json::Value affiliate(Json::objectValue);
    affiliate["is_active"] = true;
    affiliate["email"] = "affiliate@example.invalid";
    CHECK(sdk.update_oa_user_affiliate("..", affiliate) == 0 && matchesRequest("PUT", "affiliates/%2E%2E", affiliate));
    CHECK(transfers == before + 3 && sdk.get_raw_resp() == reply);
    const auto& received = sdk.get_json_resp();
    CHECK(received["data"]["id"] == "retained" && received["metadata"]["wide"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
    CHECK(received.isMember("extra") && received["extra"].isNull());

    CHECK(sdk.update_oa_user_admin("", changes) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.update_oa_user_affiliate("", affiliate) == CRoute4Me::ERR_PARAM);
    return transfers == before + 3 && sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull();
}

bool requestsAndAliases(AccountClient& sdk)
{
    Json::Value fields(Json::objectValue);
    fields["name"] = "Offline caf\xc3\xa9";
    fields["enabled"] = false;
    fields["extension"]["minimum"] = std::numeric_limits<Json::Int64>::min();
    fields["extension"]["maximum"] = std::numeric_limits<Json::UInt64>::max();
    fields["extension"]["values"].append(Json::Value());
    fields["extension"]["values"].append(true);
    const Json::Value original(fields), empty(Json::objectValue);
    for (unsigned operation = 0; operation != 4; ++operation) {
        status = operation % 2 ? 200 : 201; response = reply;
        const auto before = transfers;
        CHECK(write(sdk, operation, fields, "0001 /&+?#%") == 0 && transfers == before + 1);
        CHECK(fields == original && matches(operation, original, "0001%20%2F%26%2B%3F%23%25"));
        CHECK(sdk.get_raw_resp() == reply && sdk.get_json_resp()["data"]["extension"][0].isNull());
        CHECK(sdk.get_json_resp()["metadata"]["wide"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
        CHECK(sdk.get_json_resp().isMember("extra"));
        CHECK(write(sdk, operation, empty) == 0 && matches(operation, empty));
    }
    status = 200;
    for (unsigned operation : {1U, 3U}) {
        for (const auto& id : {std::pair{".", "%2E"}, std::pair{"..", "%2E%2E"}, std::pair{"caf\xc3\xa9", "caf%C3%A9"}})
            CHECK(write(sdk, operation, fields, id.first) == 0 && matches(operation, fields, id.second));
        CHECK(write(sdk, operation, fields, std::string("x\0y", 3)) == 0 && matches(operation, fields, "x%00y"));
        // Both arguments refer to SDK-owned response storage during this call.
        response = "{\"flag\":false}";
        CHECK(sdk.get_subusers() == 0);
        const std::string& id = sdk.raw_response_ref();
        const Json::Value expected(sdk.get_json_resp());
        response = reply;
        CHECK(write(sdk, operation, sdk.get_json_resp(), id) == 0 && matches(operation, expected, "%7B%22flag%22%3Afalse%7D"));
        response = "{\"fields\":{\"flag\":false}}";
        CHECK(sdk.get_subusers() == 0);
        const Json::Value child(sdk.get_json_resp()["fields"]);
        response = reply;
        CHECK(write(sdk, operation, sdk.get_json_resp()["fields"], sdk.raw_response_ref()) == 0);
        CHECK(matches(operation, child, "%7B%22fields%22%3A%7B%22flag%22%3Afalse%7D%7D"));
    }
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const Json::Value empty(Json::objectValue);
    CRoute4Me noKey("");
    for (unsigned operation = 0; operation != 4; ++operation) {
        response = reply;
        CHECK(write(sdk, operation, empty) == 0);
        const auto before = transfers;
        for (const auto& invalid : {Json::Value(), Json::Value(true), Json::Value(1), Json::Value("fields"), Json::Value(Json::arrayValue)})
            CHECK(write(sdk, operation, invalid) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
        CHECK(write(noKey, operation, empty) == CRoute4Me::ERR_PARAM);
        if (operation % 2) {
            CHECK(write(sdk, operation, empty, "") == CRoute4Me::ERR_PARAM);
            CHECK(write(sdk, operation, empty, "escape-failure") == CRoute4Me::ERR_CURL);
        }
        CHECK(transfers == before && detached());
    }
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    const Json::Value fields(Json::objectValue);
    struct Failure { long http; const char* body; int error; };
    for (const auto& failure : {Failure{403, "denied", CRoute4Me::ERR_HTTP}, Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
            Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "{\"data\":[]}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"data\":{},\"data\":{}}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"errors\":[\"denied\"],\"detail\":\"retained\"}", CRoute4Me::ERR_API}}) {
        status = 200; response = reply;
        CHECK(write(sdk, 0, fields) == 0);
        status = failure.http; response = failure.body;
        const auto before = transfers;
        CHECK(write(sdk, 0, fields) == failure.error && transfers == before + 1 && matches(0, fields));
        CHECK(sdk.get_raw_resp() == response && (!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("metadata")));
    }
    CHECK(sdk.get_json_resp()["detail"] == "retained");
    for (unsigned operation : {1U, 3U}) {
        status = 307; response = "redirect";
        redirectUrl = "https://oa.route4me.com/api/v1/user/redirect-target";
        const auto before = transfers;
        CHECK(write(sdk, operation, fields) == CRoute4Me::ERR_HTTP && transfers == before + 1 && matches(operation, fields));
        CHECK(sdk.get_raw_resp() == "redirect" && sdk.get_json_resp().isNull());
    }
    redirectUrl.clear(); status = 200; response = reply; transferResult = CURLE_RECV_ERROR;
    const auto before = transfers;
    CHECK(write(sdk, 2, fields) == CRoute4Me::ERR_CURL_RESP && transfers == before + 1 && matches(2, fields));
    CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    transferResult = CURLE_OK;
    CHECK(write(sdk, 2, fields) == 0 && matches(2, fields));
    response = "false";
    CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
    CHECK(write(sdk, 1, Json::Value()) == CRoute4Me::ERR_PARAM_TP && sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());

    // A preexisting public PUT still follows its same-origin redirect once.
    redirectUrl = "https://www.route4me.com/api.v4/route.php?redirected=1";
    onRequest = [](const CapturedRequest& request) {
        status = request.url == redirectUrl ? 200 : 307;
        response = "{\"legacy\":true}";
    };
    const auto legacyBefore = transfers;
    const int legacyResult = sdk.update_route("route", fields);
    onRequest = nullptr;
    CHECK(legacyResult == 0 && transfers == legacyBefore + 2 && captured.url == redirectUrl);
    CHECK(captured.method == "PUT" && captured.headers.empty() && usedVerbose && detached());
    CHECK(sdk.get_json_resp()["legacy"] == true);
    redirectUrl.clear(); response = reply;
    return write(sdk, 3, fields) == 0 && matches(3, fields);
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        AccountClient sdk("key&value", true);
        passed = requestsAndAliases(sdk) && adminAndAffiliateWrites(sdk) && validation(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
