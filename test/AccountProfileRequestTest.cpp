#include "SimulatedCurl.h"

#include <deque>
#include <initializer_list>
#include <iostream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
const std::string profile = "https://wh.route4me.com/modules/api/v5.0/profile-api?api_key=test%26key";
const std::string owner = "https://api.route4me.com/api.v4/user.php?api_key=test%26key&member_id=5000000000";
const std::string account = R"({"member_id":12,"root_member_id":5000000000,"preferred_units":"km","extra":false})";
struct Reply {
    std::string url, body;
    long code = 200;
    CURLcode transfer = CURLE_OK;
    bool jsonHeaders = true;
};
std::deque<Reply> replies;
bool matched;

void plan(std::initializer_list<Reply> next)
{
    replies.assign(next);
    matched = true;
}

void reply(const CapturedRequest& request)
{
    if (replies.empty()) {
        matched = false;
        transferResult = CURLE_ABORTED_BY_CALLBACK;
        return;
    }
    const auto next = replies.front();
    replies.pop_front();
    const std::vector<std::string> expectedHeaders = next.jsonHeaders
        ? std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}
        : std::vector<std::string>{};
    matched = matched && request.method == "GET" && request.url == next.url && request.payload.empty() &&
              request.headers == expectedHeaders;
    status = next.code;
    response = next.body;
    transferResult = next.transfer;
}

bool complete() { return matched && replies.empty() && detached(); }

bool memberReads(CRoute4Me& sdk)
{
    const std::string drivers = "https://api.route4me.com/api/drivers/view_drivers.php?api_key=test%26key";
    const std::string rows = R"([{"member_id":"0042","extension":null},{"member_id":5000000000}])";
    plan({{drivers, rows}});
    if (sdk.get_drivers_v4() != 0 || !complete() || sdk.get_raw_resp() != rows ||
        sdk.get_json_resp()[0]["member_id"] != "0042" || sdk.get_json_resp()[1]["member_id"].asInt64() != 5000000000LL)
        return false;
    plan({{drivers, "{}"}});
    if (sdk.get_drivers_v4() != CRoute4Me::ERR_JSON || !complete()) return false;
    plan({{drivers, "{}", 403}});
    if (sdk.get_drivers_v4() != CRoute4Me::ERR_HTTP || !complete()) return false;
    plan({{drivers, "[]"}});
    if (sdk.get_drivers_v4() != 0 || !complete() || !sdk.get_json_resp().empty()) return false;
    const std::string directory = "https://www.route4me.com/api/member/view_users.php?api_key=test%26key";
    const std::string single = "https://api.route4me.com/api.v4/user.php?api_key=test%26key&member_id=001%26x";
    plan({});
    const auto before = transfers;
    if (sdk.get_user_v4("") != CRoute4Me::ERR_PARAM || sdk.get_users_page_v4(-1, 0) != CRoute4Me::ERR_PARAM ||
        sdk.get_users_page_v4(10, -1) != CRoute4Me::ERR_PARAM || transfers != before || !complete())
        return false;
    plan({{single, R"({"member_id":"001&x","field":null})"}});
    if (sdk.get_user_v4("001&x") != 0 || sdk.get_json_resp()["member_id"] != "001&x" || !complete())
        return false;
    plan({{directory + "&limit=10&offset=5", R"([{"member_id":20},{"member_id":10}])"}});
    if (sdk.get_users_page_v4(10, 5) != 0 || sdk.get_json_resp()[0]["member_id"] != 20 || !complete())
        return false;
    plan({{directory + "&limit=0&offset=0", "[]"}});
    if (sdk.get_users_page_v4(0, 0) != 0 || !sdk.get_json_resp().isArray() || !complete())
        return false;
    plan({{single, "{}", 404}});
    if (sdk.get_user_v4("001&x") != CRoute4Me::ERR_HTTP || !complete())
        return false;
    plan({{directory + "&limit=10&offset=5", "[] trailing"}});
    if (sdk.get_users_page_v4(10, 5) != CRoute4Me::ERR_JSON || !complete())
        return false;
    plan({{directory, "[]", 200, CURLE_OK, false}});
    if (sdk.get_users() != 0 || !complete())
        return false;
    plan({{"https://www.route4me.com/api.v4/user.php?api_key=test%26key", "[]", 200, CURLE_OK, false}});
    return sdk.get_subusers() == 0 && complete();
}

bool sessionStatus(CRoute4Me& sdk)
{
    const std::string url = "https://www.route4me.com/datafeed/session/validate_session.php"
        "?api_key=test%26key&format=json&member_id=005&session_guid=session%20%26%2F%2B";
    for (bool authenticated : {true, false}) {
        const std::string response = authenticated ? R"({"authenticated":true})" : R"({"authenticated":false})";
        plan({{url, response, 200, CURLE_OK, false}});
        if (sdk.validate_session("session &/+", "005") != 0 || !complete() ||
            sdk.get_json_resp()["authenticated"] != authenticated)
            return false;
    }
    return true;
}

bool expireSession(CRoute4Me& sdk)
{
    const std::string url = "https://api.route4me.com/datafeed/session/expire_session.php"
        "?api_key=test%26key&format=json&session_guid=sample%20%26%2F&user_id=0005";
    plan({});
    if (sdk.expire_member_session("", "0005") != CRoute4Me::ERR_PARAM ||
        sdk.expire_member_session("sample", "") != CRoute4Me::ERR_PARAM || !complete()) return false;
    for (const char* value : {"true", R"({"extra":null})"}) {
        plan({{url, value}});
        if (sdk.expire_member_session("sample &/", "0005") != 0 || sdk.get_raw_resp() != value ||
            usedVerbose || !complete()) return false;
    }
    plan({{url, "invalid JSON"}});
    if (sdk.expire_member_session("sample &/", "0005") != CRoute4Me::ERR_JSON || !complete()) return false;
    plan({{url, "{}", 403}});
    if (sdk.expire_member_session("sample &/", "0005") != CRoute4Me::ERR_HTTP || !complete()) return false;
    plan({{url, "[]"}});
    return sdk.expire_member_session("sample &/", "0005") == 0 && sdk.get_json_resp().isArray() && complete();
}

bool check(CRoute4Me& sdk)
{
    const std::string settings = "https://wh.route4me.com/modules/api/v5.0/member-configuration-settings?api_key=test%26key";
    const std::string rows = R"({"result":"OK","data":[{"config_key":"fixture","config_value":null,"is_hidden_value":true}],"extra":12})";
    plan({{settings, rows}});
    if (sdk.get_member_configuration_settings_v5() != 0 || !complete() || sdk.get_raw_resp() != rows ||
        sdk.get_json_resp()["data"][0]["is_hidden_value"] != true || sdk.get_json_resp()["extra"] != 12)
        return false;
    for (const char* invalid : {"[]", "{}", R"({"data":{}})"}) {
        plan({{settings, invalid}});
        if (sdk.get_member_configuration_settings_v5() != CRoute4Me::ERR_JSON || !complete()) return false;
    }
    plan({{settings, "{}", 403}});
    if (sdk.get_member_configuration_settings_v5() != CRoute4Me::ERR_HTTP || !complete()) return false;
    plan({{settings, R"({"data":[]})"}});
    if (sdk.get_member_configuration_settings_v5() != 0 || !complete() ||
        !sdk.get_json_resp()["data"].empty()) return false;
    const std::string config = "https://wh.route4me.com/modules/api/v5.0/auth-history/apiconf?api_key=test%26key";
    const std::string groups = R"({"api_capabilities":{"list":true},"api_preferences":[],"extension":null})";
    plan({{config, groups}});
    if (sdk.get_auth_history_config_v5() != 0 || !complete() || sdk.get_raw_resp() != groups ||
        sdk.get_json_resp()["api_capabilities"]["list"] != true ||
        !sdk.get_json_resp()["api_preferences"].isArray() || !sdk.get_json_resp().isMember("extension"))
        return false;
    plan({{config, "[]"}});
    if (sdk.get_auth_history_config_v5() != CRoute4Me::ERR_JSON || !complete()) return false;
    plan({{config, "{}", 403}});
    if (sdk.get_auth_history_config_v5() != CRoute4Me::ERR_HTTP || !complete()) return false;
    const std::string capabilities = "https://api.route4me.com/api/member/capabilities.php?api_key=test%26key";
    const std::string fields = R"({"avoid":["tolls"],"features":{"commercial":false},"extension":null})";
    plan({{capabilities, fields}});
    if (sdk.get_member_capabilities_v4() != 0 || !complete() || sdk.get_raw_resp() != fields ||
        !sdk.get_json_resp().isMember("extension") || sdk.get_json_resp()["features"]["commercial"] != false)
        return false;
    plan({{capabilities, "[]"}});
    if (sdk.get_member_capabilities_v4() != CRoute4Me::ERR_JSON || !complete()) return false;
    plan({{capabilities, "{}", 403}});
    if (sdk.get_member_capabilities_v4() != CRoute4Me::ERR_HTTP || !complete()) return false;
    plan({{profile, account}});
    if (sdk.get_account_profile_v5() != 0 || !complete() || sdk.get_raw_resp() != account ||
        sdk.get_json_resp()["extra"] != false)
        return false;
    std::string unit;
    plan({{profile, account}, {owner, R"({"preferred_units":"mi"})"}});
    if (sdk.get_account_preferred_unit_v5(unit) != 0 || unit != "mi" || !complete())
        return false;
    for (const char* invalid : {"[]", "{}", R"({"root_member_id":null})", R"({"root_member_id":0})",
                                R"({"root_member_id":-1})", R"({"root_member_id":"12"})",
                                R"({"root_member_id":1.0})", R"({"root_member_id":true})"}) {
        plan({{profile, invalid}});
        if (sdk.get_account_preferred_unit_v5(unit) != CRoute4Me::ERR_JSON || unit != "mi" || !complete())
            return false;
    }
    plan({{profile, "{}", 403}});
    if (sdk.get_account_preferred_unit_v5(unit) != CRoute4Me::ERR_HTTP || !complete() || unit != "mi")
        return false;
    plan({{profile, account}, {owner, "{}", 404}});
    if (sdk.get_account_preferred_unit_v5(unit) != CRoute4Me::ERR_HTTP || !complete() || unit != "mi")
        return false;
    for (const char* invalid : {"[]", "{}", "invalid JSON", R"({"preferred_units":12})"}) {
        plan({{profile, account}, {owner, invalid}});
        if (sdk.get_account_preferred_unit_v5(unit) != CRoute4Me::ERR_JSON || unit != "mi" || !complete())
            return false;
    }
    plan({{profile, account}, {owner, "", 200, CURLE_COULDNT_CONNECT}});
    if (sdk.get_account_preferred_unit_v5(unit) != CRoute4Me::ERR_CURL_RESP || unit != "mi" || !complete())
        return false;
    plan({{profile, account}, {owner, R"({"preferred_units":"km"})"}});
    return sdk.get_account_preferred_unit_v5(unit) == 0 && unit == "km" && complete();
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("test&key");
        simulated_curl::onRequest = reply;
        CRoute4Me verboseSdk("test&key", true);
        passed = check(sdk) && memberReads(sdk) && sessionStatus(sdk) && expireSession(verboseSdk);
        simulated_curl::onRequest = nullptr;
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Account profile or owner-unit request failed\n";
    return passed ? 0 : 1;
}
