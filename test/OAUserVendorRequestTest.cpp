#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "OA user vendor check failed at line " << __LINE__ << ": " << #expr << '\n'; return false; } } while (false)
class TestRoute4Me : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    const std::string& raw_response_ref() const { return m_raw_resp; }
};

const std::string base = "https://oa.route4me.com/api/v1/user/vendors";
const char* replies[] = {
    R"({"data":[{"vendor_id":"001","name":"fixture","nested":{"wide":18446744073709551615,"flags":[false,null,false]}}],"metadata":{"next":"opaque"},"extra":null})",
    R"({"data":[{"vendor_id":"001","is_active":true,"nested":{"count":5000000000}}],"metadata":{"total":1},"extra":false})",
    R"({"data":{"vendor_id":"001","name":"fixture","nested":{"wide":18446744073709551615,"tags":["same","same"],"optional":null}},"metadata":{"extra":true},"extra":null})"
};

int call(CRoute4Me& sdk, unsigned operation, const std::string& id = "vendor")
{
    if (operation == 0) return sdk.get_oa_user_vendors();
    if (operation == 1) return sdk.get_oa_active_user_vendors();
    return sdk.get_oa_user_vendor(id);
}

bool matches(unsigned operation, const std::string& encoded = "vendor")
{
    const std::string suffix = operation == 0 ? "" : operation == 1 ? "/active" : "/" + encoded;
    CHECK(captured.method == "GET" && captured.payload.empty());
    CHECK(captured.url == base + suffix + "?api_key=key%26value");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    return !usedVerbose && !usedMime && !usedHeaderCallback && detached();
}

bool requests(TestRoute4Me& sdk)
{
    for (unsigned operation = 0; operation != 3; ++operation) {
        response = replies[operation];
        const auto before = transfers;
        CHECK(call(sdk, operation) == 0 && transfers == before + 1 && matches(operation));
        CHECK(sdk.get_raw_resp() == response);
        const auto& reply = sdk.get_json_resp();
        CHECK(reply.isMember("metadata") && reply.isMember("extra"));
        if (operation == 0) {
            CHECK(reply["data"][0]["nested"]["wide"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
            CHECK(reply["data"][0]["nested"]["flags"].size() == 3);
        } else if (operation == 1) CHECK(reply["data"][0]["nested"]["count"].asInt64() == 5000000000LL);
        else {
            CHECK(reply["data"]["nested"]["wide"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
            CHECK(reply["data"]["nested"]["tags"].size() == 2);
            CHECK(reply["data"]["nested"]["optional"].isNull());
        }
        response = operation == 2 ? R"({"data":{}})" : R"({"data":[]})";
        CHECK(call(sdk, operation) == 0 && matches(operation) && sdk.get_json_resp()["data"].empty());
    }
    response = replies[2];
    for (const auto& id : {std::pair{"001", "001"}, std::pair{"18446744073709551615", "18446744073709551615"},
            std::pair{"a /&+?#%", "a%20%2F%26%2B%3F%23%25"}, std::pair{".", "%2E"},
            std::pair{"..", "%2E%2E"}, std::pair{"caf\xc3\xa9", "caf%C3%A9"}}) {
        const std::string value(id.first), original(value);
        CHECK(sdk.get_oa_user_vendor(value) == 0 && value == original && matches(2, id.second));
    }
    CHECK(sdk.get_oa_user_vendor(std::string("x\0y", 3)) == 0 && matches(2, "x%00y"));
    const std::string longId = std::string(4096, 'x') + "/tail";
    CHECK(sdk.get_oa_user_vendor(longId) == 0 && matches(2, std::string(4096, 'x') + "%2Ftail"));

    // Exercise a genuine protected-buffer alias; get_raw_resp() returns a copy.
    response = "prior /&+";
    CHECK(sdk.export_tracking_history_v5(Json::Value(Json::objectValue)) == 0);
    const std::string& prior = sdk.raw_response_ref();
    CHECK(prior == "prior /&+");
    response = replies[2];
    CHECK(sdk.get_oa_user_vendor(prior) == 0 && matches(2, "prior%20%2F%26%2B"));
    return sdk.get_raw_resp() == response;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    CHECK(sdk.get_oa_user_vendor("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    CHECK(sdk.get_oa_user_vendor("escape-failure") == CRoute4Me::ERR_CURL);
    CRoute4Me missingKey(""), badKey("escape-failure");
    for (unsigned operation = 0; operation != 3; ++operation) {
        CHECK(call(missingKey, operation) == CRoute4Me::ERR_PARAM);
        CHECK(missingKey.get_json_resp().isNull() && missingKey.get_raw_resp().empty());
        CHECK(call(badKey, operation) == CRoute4Me::ERR_CURL);
    }
    return transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (unsigned operation = 0; operation != 3; ++operation) {
        const std::string success = operation == 2 ? R"({"data":{},"stale":true})" : R"({"data":[],"stale":true})";
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{401, "denied", CRoute4Me::ERR_HTTP},
                Failure{404, "{}", CRoute4Me::ERR_HTTP}, Failure{503, "{}", CRoute4Me::ERR_HTTP},
                Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "{", CRoute4Me::ERR_JSON},
                Failure{200, "{} trailing", CRoute4Me::ERR_JSON}, Failure{200, "{\"data\":[],\"data\":[]}", CRoute4Me::ERR_JSON},
                Failure{200, "true", CRoute4Me::ERR_JSON}, Failure{200, "[]", CRoute4Me::ERR_JSON},
                Failure{200, "{}", CRoute4Me::ERR_JSON}, Failure{200, "{\"data\":null}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"data\":1}", CRoute4Me::ERR_JSON},
                Failure{200, operation == 2 ? "{\"data\":[]}" : "{\"data\":{}}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"],\"detail\":\"retained\"}", CRoute4Me::ERR_API}}) {
            status = 200; response = success; CHECK(call(sdk, operation) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call(sdk, operation) == failure.error && sdk.get_err_code() == failure.error && transfers == before + 1);
            CHECK(sdk.get_raw_resp() == response && detached());
            const auto& reply = sdk.get_json_resp();
            CHECK(!reply.isObject() || !reply.isMember("stale"));
            if (failure.http == 200 && response == "{}") CHECK(reply.isObject() && reply.empty());
        }
        CHECK(sdk.get_json_resp()["detail"] == "retained");
        status = 200; response = replies[operation]; transferResult = CURLE_RECV_ERROR;
        CHECK(call(sdk, operation) == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK; failInfo = true;
        CHECK(call(sdk, operation) == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false; failSetopt = true;
        const auto before = transfers;
        CHECK(call(sdk, operation) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call(sdk, operation) == 0 && matches(operation));
        response = "false";
        CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
        response = replies[operation];
        CHECK(call(sdk, operation) == 0 && matches(operation));
    }
    response = "7"; CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
    CHECK(sdk.get_oa_user_vendor("") == CRoute4Me::ERR_PARAM && sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    response = R"({"data":[]})";
    CHECK(sdk.get_oa_api_keys("synthetic-session") == 0 && captured.headers.back() == "x-auth-token: synthetic-session" && !usedVerbose);
    CHECK(sdk.get_oa_user_vendors() == 0 && matches(0));
    Json::Value ids(Json::arrayValue); ids.append("vehicle");
    status = 202; response.clear(); responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = replies[1];
    CHECK(sdk.get_oa_active_user_vendors() == 0 && matches(1) && !sdk.get_json_resp().isMember("jobId"));
    // The earlier vendor catalog and legacy user read keep their own contracts.
    status = 503; response = R"({"legacy":true})";
    CHECK(sdk.get_oa_vendors() == 0 && sdk.get_json_resp()["legacy"] == true);
    CHECK(captured.url == "https://oa.route4me.com/api/v1/vendors?api_key=key%26value");
    CHECK(captured.method == "GET" && captured.payload.empty() && detached());
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && usedVerbose && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/user.php?api_key=key%26value");
    status = 200; response = replies[2]; responseHeaders.clear();
    return sdk.get_oa_user_vendor("vendor") == 0 && matches(2);
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        TestRoute4Me sdk("key&value", true);
        passed = requests(sdk) && validation(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
