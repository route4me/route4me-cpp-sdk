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
    matched = matched && request.method == "GET" && request.url == next.url && request.payload.empty() &&
              request.headers == std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"};
    status = next.code;
    response = next.body;
    transferResult = next.transfer;
}

bool complete() { return matched && replies.empty() && detached(); }

bool check(CRoute4Me& sdk)
{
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
        passed = check(sdk);
        simulated_curl::onRequest = nullptr;
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Account profile or owner-unit request failed\n";
    return passed ? 0 : 1;
}
