#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/team/users";

bool matches(const std::string& method, const std::string& path = "", const Json::Value& body = Json::Value(),
             const std::string& base = endpoint)
{
    if (captured.method != method || captured.url != base + path + "?api_key=key%26value" || !detached() ||
        usedHeaderCallback ||
        captured.headers != std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"})
        return false;
    if (body.isNull()) return captured.payload.empty();
    Json::Value decoded;
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    std::istringstream input(captured.payload);
    return Json::parseFromStream(reader, input, &decoded, &errors) && decoded == body;
}

bool v4MemberWrites(CRoute4Me& sdk)
{
    auto check = [&](bool passed, const char* step) {
        if (!passed) std::cerr << step << " failed (SDK code " << sdk.get_err_code() << ")\n";
        return passed;
    };
    const std::string base = "https://api.route4me.com/api.v4/user.php";
    Json::Value member(Json::objectValue);
    member["member_first_name"] = "Synthetic member";
    member["custom_data"]["extension"] = Json::Value();
    member["is_readonly"] = false;
    const auto original = member;
    response = R"({"member_id":5000000000})";
    if (!check(sdk.create_user_v4(member) == 0 && matches("POST", "", original, base) && member == original,
               "Create request"))
        return false;
    member["member_id"] = "00042";
    const auto update = member;
    if (!check(sdk.update_user_v4(member) == 0 && matches("PUT", "", update, base) && member == update,
               "Update request"))
        return false;
    Json::Value deletion(Json::objectValue);
    deletion["member_id"] = std::numeric_limits<Json::UInt64>::max();
    response = R"({"status":true,"extra":null})";
    if (!check(sdk.delete_user_v4(deletion["member_id"]) == 0 && matches("DELETE", "", deletion, base) &&
               sdk.get_json_resp().isMember("extra"), "Delete request with unsigned ID"))
        return false;
    const auto before = transfers;
    if (!check(sdk.create_user_v4(Json::Value(Json::arrayValue)) == CRoute4Me::ERR_PARAM_TP &&
        sdk.update_user_v4(original) == CRoute4Me::ERR_PARAM && sdk.delete_user_v4(false) == CRoute4Me::ERR_PARAM &&
        sdk.delete_user_v4(-1) == CRoute4Me::ERR_PARAM && sdk.delete_user_v4("") == CRoute4Me::ERR_PARAM &&
        transfers == before, "Local validation"))
        return false;
    response = R"({"status":false})";
    if (!check(sdk.delete_user_v4("00042") == CRoute4Me::ERR_API, "Declined deletion")) return false;
    response = R"({"status":1})";
    if (!check(sdk.delete_user_v4("00042") == CRoute4Me::ERR_JSON, "Invalid deletion status")) return false;
    status = 403;
    if (!check(sdk.update_user_v4(member) == CRoute4Me::ERR_HTTP, "HTTP failure")) return false;
    status = 200;
    response = "[] trailing";
    if (!check(sdk.create_user_v4(original) == CRoute4Me::ERR_JSON, "Malformed response")) return false;
    response = R"({"status":true})";
    deletion["member_id"] = "00042";
    return check(sdk.delete_user_v4("00042") == 0 && matches("DELETE", "", deletion, base) &&
        transfers == before + 5, "Reuse after failures");
}

bool requests(CRoute4Me& sdk)
{
    response = "[{\"member_id\":5000000000,\"member_first_name\":\"Example\",\"custom_data\":[]}]";
    auto before = transfers;
    if (sdk.get_team_users() != 0 || transfers != before + 1 || !matches("GET") ||
        !sdk.get_json_resp().isArray() || sdk.get_json_resp()[0]["member_id"].asUInt64() != 5000000000ULL ||
        sdk.get_raw_resp() != response)
        return false;
    response = "[]";
    if (sdk.get_team_users() != 0 || !sdk.get_json_resp().isArray() || !sdk.get_json_resp().empty()) return false;

    Json::Value data(Json::objectValue);
    data["member_first_name"] = "Caf\xc3\xa9 + &";
    data["member_email"] = "example@example.invalid";
    data["OWNER_MEMBER_ID"] = Json::Int64(5000000000LL);
    data["READONLY_USER"] = false;
    data["DriverHourlyRate"] = 25.5;
    data["extension"]["optional"] = Json::Value();
    data["extension"]["wide"] = std::numeric_limits<Json::UInt64>::max();
    data["extension"]["items"].append("repeat");
    data["extension"]["items"].append("repeat");
    data["api_key"] = "body-only";
    const auto original = data;
    response = "[{\"member_id\":5000000000}]";
    before = transfers;
    if (sdk.create_team_user(data) != 0 || transfers != before + 1 || data != original ||
        !matches("POST", "", original) || !sdk.get_json_resp().isArray()) return false;
    for (const auto& item : {std::pair{"5000000000", "/5000000000"},
                             std::pair{"id /&+?#", "/id%20%2F%26%2B%3F%23"},
                             std::pair{".", "/%2E"}, std::pair{"..", "/%2E%2E"},
                             std::pair{"caf\xc3\xa9", "/caf%C3%A9"}}) {
        before = transfers;
        if (sdk.get_team_user(item.first) != 0 || !matches("GET", item.second) ||
            sdk.update_team_user(item.first, data) != 0 || !matches("PATCH", item.second, original) ||
            data != original || sdk.delete_team_user(item.first) != 0 || !matches("DELETE", item.second) ||
            transfers != before + 3) return false;
    }
    // Preserve object envelopes too; callers inspect the service's full JSON.
    response = "{\"data\":[{\"member_id\":5}],\"extension\":null}";
    return sdk.get_team_users() == 0 && matches("GET") && sdk.get_json_resp().isMember("extension");
}

bool validation(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    for (const auto& invalid : {Json::Value(), Json::Value("text"), Json::Value(true), Json::Value(Json::arrayValue)}) {
        const auto before = transfers;
        if (sdk.create_team_user(invalid) != CRoute4Me::ERR_PARAM_TP ||
            sdk.update_team_user("1", invalid) != CRoute4Me::ERR_PARAM_TP || transfers != before) return false;
    }
    for (const char* id : {static_cast<const char*>(nullptr), ""}) {
        const auto before = transfers;
        if (sdk.get_team_user(id) != CRoute4Me::ERR_PARAM || sdk.delete_team_user(id) != CRoute4Me::ERR_PARAM ||
            sdk.update_team_user(id, object) != CRoute4Me::ERR_PARAM || transfers != before) return false;
    }
    const auto before = transfers;
    if (sdk.get_team_user("escape-failure") != CRoute4Me::ERR_CURL ||
        sdk.update_team_user("escape-failure", object) != CRoute4Me::ERR_CURL ||
        sdk.delete_team_user("escape-failure") != CRoute4Me::ERR_CURL || transfers != before) return false;
    CRoute4Me badKey("escape-failure");
    return badKey.get_team_users() == CRoute4Me::ERR_CURL &&
        badKey.create_team_user(object) == CRoute4Me::ERR_CURL && transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    struct Failure { long status; const char* body; int code; };
    for (int operation = 0; operation < 5; ++operation) {
        auto call = [&] {
            if (operation == 0) return sdk.get_team_users();
            if (operation == 1) return sdk.create_team_user(object);
            if (operation == 2) return sdk.get_team_user("1");
            if (operation == 3) return sdk.update_team_user("1", object);
            return sdk.delete_team_user("1");
        };
        for (const auto& failure : {Failure{404, "{}", CRoute4Me::ERR_HTTP}, Failure{406, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "[", CRoute4Me::ERR_JSON}, Failure{200, "[] trailing", CRoute4Me::ERR_JSON},
                Failure{200, "[{\"member_id\":1,\"member_id\":2}]", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200;
            response = "{\"stale\":true}";
            if (call() != 0) return false;
            status = failure.status;
            response = failure.body;
            const auto before = transfers;
            const int code = call();
            if (code != failure.code || transfers != before + 1 ||
                (sdk.get_json_resp().isObject() && sdk.get_json_resp().isMember("stale")) || !detached()) {
                std::cerr << "Failure case: operation=" << operation << " HTTP=" << status << " SDK=" << code << '\n';
                return false;
            }
        }
        status = 200;
        response = "[]";
        transferResult = CURLE_RECV_ERROR;
        const bool transferFailed = call() == CRoute4Me::ERR_CURL_RESP && detached();
        transferResult = CURLE_OK;
        failInfo = true;
        const bool infoFailed = call() == CRoute4Me::ERR_CURL_RESP && detached();
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        const bool setupFailed = call() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached();
        failSetopt = false;
        if (!transferFailed || !infoFailed || !setupFailed || call() != 0 || !detached()) return false;
    }
    // Existing member APIs retain their endpoints and header-free request behavior.
    if (sdk.get_subusers() != 0 || captured.method != "GET" || !captured.headers.empty() ||
        !captured.payload.empty() || captured.url !=
        "https://www.route4me.com/api.v4/user.php?api_key=key%26value") return false;
    return sdk.get_team_users() == 0 && matches("GET");
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk);
        if (!passed) std::cerr << "Team user request contract failed\n";
        if (passed) { passed = validation(sdk); if (!passed) std::cerr << "Team user validation failed\n"; }
        if (passed) { passed = errorsAndReuse(sdk); if (!passed) std::cerr << "Team user errors or reuse failed\n"; }
        if (passed) { passed = v4MemberWrites(sdk); if (!passed) std::cerr << "V4 member write failed\n"; }
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
