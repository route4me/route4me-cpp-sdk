#include "SimulatedCurl.h"
#include <iostream>
#include <limits>
#include <sstream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "OA deactivation check failed at line " << __LINE__ << ": " << #expr << '\n'; return false; } } while (false)

class DeactivationClient : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    const std::string& raw_response_ref() const { return m_raw_resp; }
};

struct Operation {
    const char* resource;
    int (CRoute4Me::*call)(const std::string&);
};
const Operation operations[] = {
    {"admins", &CRoute4Me::deactivate_oa_user_admin},
    {"affiliates", &CRoute4Me::deactivate_oa_user_affiliate},
    {"participants", &CRoute4Me::deactivate_oa_participant},
    {"vendors", &CRoute4Me::deactivate_oa_user_vendor}
};
const char* success = R"({"data":{"id":"retained","is_active":false,"extension":[null,false]},"metadata":{"wide":18446744073709551615},"extra":null})";

bool matches(const Operation& operation, const std::string& encoded)
{
    CHECK(captured.method == "PATCH");
    CHECK(captured.url == "https://oa.route4me.com/api/v1/user/" + std::string(operation.resource) + "/" + encoded + "?api_key=key%26value");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    Json::Value sent;
    std::string errors;
    std::istringstream input(captured.payload);
    CHECK(Json::parseFromStream(Json::CharReaderBuilder(), input, &sent, &errors));
    CHECK(sent.isObject() && sent.size() == 1 && sent["is_active"].isBool() && !sent["is_active"].asBool());
    return !usedVerbose && !usedHeaderCallback && !usedMime && detached();
}

bool requestsAndValidation(DeactivationClient& sdk)
{
    CRoute4Me noKey("");
    for (const auto& operation : operations) {
        response = success;
        auto before = transfers;
        CHECK((sdk.*operation.call)("0001 /&+?#%") == 0 && transfers == before + 1);
        CHECK(matches(operation, "0001%20%2F%26%2B%3F%23%25") && sdk.get_raw_resp() == success);
        CHECK(sdk.get_json_resp()["data"]["extension"][0].isNull() && sdk.get_json_resp()["data"]["is_active"] == false);
        CHECK(sdk.get_json_resp()["metadata"]["wide"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
        CHECK(sdk.get_json_resp().isMember("extra"));
        before = transfers;
        CHECK((sdk.*operation.call)("") == CRoute4Me::ERR_PARAM && transfers == before);
        CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
        CHECK((sdk.*operation.call)("escape-failure") == CRoute4Me::ERR_CURL && transfers == before);
        CHECK((noKey.*operation.call)("id") == CRoute4Me::ERR_PARAM && transfers == before);

        // A subclass can pass the actual raw buffer; get_raw_resp() itself returns a copy.
        response = "raw /&+";
        CHECK(sdk.export_tracking_history_v5(Json::Value(Json::objectValue)) == 0);
        const std::string& prior = sdk.raw_response_ref();
        response = success; before = transfers;
        CHECK((sdk.*operation.call)(prior) == 0 && transfers == before + 1 && matches(operation, "raw%20%2F%26%2B"));
    }
    const auto& operation = operations[0];
    for (const auto& id : {std::pair{".", "%2E"}, std::pair{"..", "%2E%2E"}, std::pair{"caf\xc3\xa9", "caf%C3%A9"}})
        CHECK((sdk.*operation.call)(id.first) == 0 && matches(operation, id.second));
    CHECK((sdk.*operation.call)(std::string("x\0y", 3)) == 0 && matches(operation, "x%00y"));
    response = "{\"data\":{},\"metadata\":[null]}";
    return (sdk.*operation.call)("id") == 0 && sdk.get_json_resp()["metadata"].isArray() && matches(operation, "id");
}

bool errorsAndReuse(DeactivationClient& sdk)
{
    const auto& operation = operations[3];
    struct Failure { long http; const char* body; int error; };
    for (const auto& failure : {Failure{307, "redirect", CRoute4Me::ERR_HTTP}, Failure{403, "denied", CRoute4Me::ERR_HTTP},
            Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "{", CRoute4Me::ERR_JSON},
            Failure{200, "{}", CRoute4Me::ERR_JSON}, Failure{200, "{\"data\":[]}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"data\":{},\"data\":{}}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"errors\":[\"denied\"],\"detail\":\"retained\"}", CRoute4Me::ERR_API}}) {
        status = 200; response = success;
        CHECK((sdk.*operation.call)("id") == 0);
        status = failure.http; response = failure.body;
        responseHeaders = "HTTP/1.1 307 Temporary Redirect\r\nLocation: https://example.invalid/followup\r\n\r\n";
        const auto before = transfers;
        CHECK((sdk.*operation.call)("id") == failure.error && sdk.get_err_code() == failure.error && transfers == before + 1);
        CHECK(matches(operation, "id") && sdk.get_raw_resp() == response);
        CHECK(!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("metadata"));
    }
    CHECK(sdk.get_json_resp()["detail"] == "retained");
    status = 200; response = success; responseHeaders.clear(); transferResult = CURLE_RECV_ERROR;
    const auto before = transfers;
    CHECK((sdk.*operation.call)("id") == CRoute4Me::ERR_CURL_RESP && transfers == before + 1 && matches(operation, "id"));
    CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    transferResult = CURLE_OK;
    CHECK((sdk.*operation.call)("id") == 0 && matches(operation, "id"));
    response = "false";
    CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
    CHECK((sdk.*operation.call)("") == CRoute4Me::ERR_PARAM && sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    // Reuse restores the legacy GET method, header policy and caller's verbose setting.
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_subusers() == 0 && usedVerbose && detached() && sdk.get_json_resp()["legacy"] == true);
    CHECK(captured.method == "GET" && captured.payload.empty() && captured.headers.empty());
    CHECK(captured.url == "https://www.route4me.com/api.v4/user.php?api_key=key%26value");
    status = 200; response = success;
    return (sdk.*operation.call)("id") == 0 && matches(operation, "id");
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        DeactivationClient sdk("key&value", true);
        passed = requestsAndValidation(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
