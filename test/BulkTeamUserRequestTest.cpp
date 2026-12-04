#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)

bool matches(const Json::Value& users, const char* conflicts = nullptr)
{
    CHECK(captured.method == "POST");
    std::string url = "https://wh.route4me.com/modules/api/v5.0/team/bulk-insert?api_key=key%26value";
    if (conflicts) url += std::string("&conflicts=") + conflicts;
    CHECK(captured.url == url);
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value decoded, expected(Json::objectValue);
    expected["users"] = users;
    std::string errors;
    std::istringstream input(captured.payload);
    CHECK(Json::parseFromStream(reader, input, &decoded, &errors) && decoded == expected);
    return true;
}

bool requests(CRoute4Me& sdk)
{
    Json::Value users(Json::arrayValue), user(Json::objectValue);
    user["member_email"] = "example@example.invalid";
    user["member_first_name"] = "Caf\xc3\xa9 + &";
    user["OWNER_MEMBER_ID"] = Json::Int64(5000000000LL);
    user["READONLY_USER"] = false;
    user["api_key"] = "body-only";
    user["extension"]["wide"] = Json::UInt64(18446744073709551615ULL);
    user["extension"]["null"] = Json::Value();
    user["extension"]["items"].append("repeat");
    user["extension"]["items"].append("repeat");
    users.append(user);
    users.append(user); // Duplicates and input order must be preserved, not deduplicated locally.
    users[1]["member_first_name"] = "Second";
    users.append(user);
    const auto original = users;
    response = "[{\"member_id\":5000000000,\"extension\":null}]";
    auto before = transfers;
    CHECK(sdk.bulk_create_team_users(users) == 0 && transfers == before + 1 && users == original);
    CHECK(matches(original) && sdk.get_raw_resp() == response);
    CHECK(sdk.get_json_resp().isArray() && sdk.get_json_resp()[0]["member_id"].asUInt64() == 5000000000ULL);
    for (const char* rule : {"fail", "overwrite", "skip"}) {
        before = transfers;
        CHECK(sdk.bulk_create_team_users(users, rule) == 0 && transfers == before + 1);
        CHECK(users == original && matches(original, rule));
    }
    response = "[]"; // Pinned cURL bulk-create response fixture.
    CHECK(sdk.bulk_create_team_users(users) == 0 && sdk.get_json_resp().isArray() && sdk.get_json_resp().empty());
    response = "{\"data\":[],\"extension\":null}";
    CHECK(sdk.bulk_create_team_users(users) == 0 && sdk.get_json_resp().isMember("extension"));
    return true;
}

bool validation(CRoute4Me& sdk)
{
    Json::Value users(Json::arrayValue);
    users.append(Json::Value(Json::objectValue));
    const auto before = transfers;
    for (const auto& invalid : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"), Json::Value(Json::objectValue)})
        CHECK(sdk.bulk_create_team_users(invalid) == CRoute4Me::ERR_PARAM_TP);
    CHECK(sdk.bulk_create_team_users(Json::Value(Json::arrayValue)) == CRoute4Me::ERR_PARAM);
    for (const auto& invalid : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"), Json::Value(Json::arrayValue)}) {
        Json::Value mixed(users);
        mixed.append(invalid);
        CHECK(sdk.bulk_create_team_users(mixed) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const char* invalid : {"", "FAIL", "skip&api_key=other", "unknown"})
        CHECK(sdk.bulk_create_team_users(users, invalid) == CRoute4Me::ERR_PARAM);
    CRoute4Me badKey("escape-failure");
    CHECK(badKey.bulk_create_team_users(users) == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    Json::Value users(Json::arrayValue);
    users.append(Json::Value(Json::objectValue));
    struct Failure { long http; const char* body; int error; };
    for (const auto& failure : {Failure{303, "[]", CRoute4Me::ERR_HTTP}, Failure{406, "{}", CRoute4Me::ERR_HTTP},
            Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
            Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
            Failure{200, "[", CRoute4Me::ERR_JSON}, Failure{200, "[] trailing", CRoute4Me::ERR_JSON},
            Failure{200, "[{\"member_id\":1,\"member_id\":2}]", CRoute4Me::ERR_JSON},
            Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
        status = 200; response = "{\"stale\":true}";
        CHECK(sdk.bulk_create_team_users(users) == 0);
        status = failure.http; response = failure.body;
        const auto before = transfers;
        CHECK(sdk.bulk_create_team_users(users) == failure.error && transfers == before + 1);
        CHECK(!sdk.get_json_resp().isMember("stale") && sdk.get_raw_resp() == response && detached());
    }
    status = 200; response = "[]";
    transferResult = CURLE_RECV_ERROR;
    CHECK(sdk.bulk_create_team_users(users) == CRoute4Me::ERR_CURL_RESP && detached());
    transferResult = CURLE_OK;
    failInfo = true;
    CHECK(sdk.bulk_create_team_users(users) == CRoute4Me::ERR_CURL_RESP && detached());
    failInfo = false;
    failSetopt = true;
    auto before = transfers;
    CHECK(sdk.bulk_create_team_users(users) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
    failSetopt = false;
    CHECK(sdk.bulk_create_team_users(users) == 0 && matches(users));
    CHECK(sdk.get_team_users() == 0 && captured.method == "GET" && captured.payload.empty());
    CHECK(captured.url == "https://wh.route4me.com/modules/api/v5.0/team/users?api_key=key%26value");
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/user.php?api_key=key%26value");
    return sdk.bulk_create_team_users(users, "skip") == 0 && matches(users, "skip");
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
