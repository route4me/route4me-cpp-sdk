#include "SimulatedCurl.h"

#include <iostream>
#include <sstream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;

bool matches(const std::string& path, const std::string& joined)
{
    if (captured.method != "PATCH" || captured.url !=
        "https://wh.route4me.com/modules/api/v5.0/team/users/" + path + "?api_key=key%26value" ||
        captured.headers != std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} ||
        usedHeaderCallback || !detached()) return false;
    Json::Value expected(Json::objectValue), decoded;
    expected["custom_data"]["driver_skills"] = joined;
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::istringstream input(captured.payload);
    std::string errors;
    return Json::parseFromStream(reader, input, &decoded, &errors) && decoded == expected;
}

bool requests(CRoute4Me& sdk)
{
    Json::Value skills(Json::arrayValue);
    skills.append("Forklift");
    skills.append("Caf\xc3\xa9 + & \"special\"");
    skills.append("Forklift");
    const auto original = skills;
    const std::string joined = "Forklift,Caf\xc3\xa9 + & \"special\",Forklift";
    response = R"([{"member_id":5000000000,"custom_data":{"driver_skills":"Forklift"},"extra":null}])";
    for (const auto& id : {std::pair{"5000000000", "5000000000"},
            std::pair{"a /&+?#", "a%20%2F%26%2B%3F%23"}, std::pair{".", "%2E"},
            std::pair{"..", "%2E%2E"}, std::pair{"caf\xc3\xa9", "caf%C3%A9"}}) {
        const auto before = transfers;
        if (sdk.add_driver_skills(id.first, skills) != 0 || transfers != before + 1 ||
            !matches(id.second, joined) || skills != original || sdk.get_raw_resp() != response ||
            sdk.get_json_resp()[0]["member_id"].asUInt64() != 5000000000ULL ||
            !sdk.get_json_resp()[0].isMember("extra")) return false;
    }
    // Match literal comma joining: no sorting, trimming, deduplication or extra delimiter escaping.
    skills = Json::Value(Json::arrayValue);
    skills.append("");
    skills.append("one,two");
    skills.append(" end ");
    skills.append("");
    response = R"({"data":[],"extension":null})";
    if (sdk.add_driver_skills("1", skills) != 0 || !matches("1", ",one,two, end ,") ||
        !sdk.get_json_resp().isMember("extension")) return false;
    skills = Json::Value(Json::arrayValue);
    skills.append("");
    if (sdk.add_driver_skills("1", skills) != 0 || !matches("1", "")) return false;
    const std::string withNul("a\0b", 3);
    skills[0] = withNul;
    return sdk.add_driver_skills("1", skills) == 0 && matches("1", withNul);
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (const auto& invalid : {Json::Value(), Json::Value("skill"), Json::Value(3),
            Json::Value(true), Json::Value(Json::objectValue)}) {
        if (sdk.add_driver_skills("1", invalid) != CRoute4Me::ERR_PARAM_TP) return false;
    }
    Json::Value skills(Json::arrayValue);
    if (sdk.add_driver_skills("1", skills) != CRoute4Me::ERR_PARAM) return false;
    skills.append("valid");
    for (const auto& invalid : {Json::Value(), Json::Value(1), Json::Value(true),
            Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
        skills.append(invalid);
        if (sdk.add_driver_skills("1", skills) != CRoute4Me::ERR_PARAM_TP) return false;
        skills.resize(1);
    }
    for (const char* id : {static_cast<const char*>(nullptr), ""}) {
        if (sdk.add_driver_skills(id, skills) != CRoute4Me::ERR_PARAM) return false;
    }
    CRoute4Me badKey("escape-failure");
    return sdk.add_driver_skills("escape-failure", skills) == CRoute4Me::ERR_CURL &&
        badKey.add_driver_skills("1", skills) == CRoute4Me::ERR_CURL && transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    Json::Value skills(Json::arrayValue);
    skills.append("First aid");
    struct Failure { long status; const char* body; int code; };
    for (const auto& failure : {Failure{403, "{}", CRoute4Me::ERR_HTTP},
            Failure{406, "{}", CRoute4Me::ERR_HTTP}, Failure{503, "{}", CRoute4Me::ERR_HTTP},
            Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
            Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "[", CRoute4Me::ERR_JSON},
            Failure{200, "[] trailing", CRoute4Me::ERR_JSON},
            Failure{200, "{\"data\":[],\"data\":null}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
        status = 200;
        response = R"({"stale":true})";
        if (sdk.add_driver_skills("1", skills) != 0) return false;
        status = failure.status;
        response = failure.body;
        const auto before = transfers;
        const auto code = sdk.add_driver_skills("1", skills);
        if (code != failure.code || transfers != before + 1 || !matches("1", "First aid") ||
            (sdk.get_json_resp().isObject() && sdk.get_json_resp().isMember("stale"))) {
            std::cerr << "Failure response HTTP=" << status << " SDK=" << code << '\n';
            return false;
        }
    }
    status = 200;
    response = "[]";
    transferResult = CURLE_RECV_ERROR;
    const bool transferFailed = sdk.add_driver_skills("1", skills) == CRoute4Me::ERR_CURL_RESP && detached();
    transferResult = CURLE_OK;
    failInfo = true;
    const bool infoFailed = sdk.add_driver_skills("1", skills) == CRoute4Me::ERR_CURL_RESP && detached();
    failInfo = false;
    failSetopt = true;
    const auto before = transfers;
    const bool setupFailed = sdk.add_driver_skills("1", skills) == CRoute4Me::ERR_CURL_RESP &&
        transfers == before && detached();
    failSetopt = false;
    if (!transferFailed || !infoFailed || !setupFailed || sdk.add_driver_skills("1", skills) != 0 ||
        !matches("1", "First aid")) return false;
    // The helper and generic update serialize the same minimal body.
    const auto helperPayload = captured.payload;
    Json::Value data(Json::objectValue);
    data["custom_data"]["driver_skills"] = "First aid";
    if (sdk.update_team_user("1", data) != 0 || captured.payload != helperPayload) return false;
    if (sdk.get_subusers() != 0 || captured.method != "GET" || !captured.payload.empty() ||
        !captured.headers.empty() || usedHeaderCallback || !detached() || captured.url !=
        "https://www.route4me.com/api.v4/user.php?api_key=key%26value") return false;
    return sdk.add_driver_skills("1", skills) == 0 && matches("1", "First aid");
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk);
        if (!passed) std::cerr << "Driver skills requests failed\n";
        if (passed) { passed = validation(sdk); if (!passed) std::cerr << "Driver skills validation failed\n"; }
        if (passed) { passed = errorsAndReuse(sdk); if (!passed) std::cerr << "Driver skills errors/reuse failed\n"; }
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
