#include "SimulatedCurl.h"

#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "OA account check failed at line " << __LINE__ << '\n'; return false; } } while (false)

class AccountClient : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    const std::string& raw() const { return m_raw_resp; }
};

const std::string base = "https://oa.route4me.com/api/v1/user/";
const char* loginReply = R"({"user":{"label":"offline","extra":[null,false]},"token":"fixture-result","metadata":{"retained":true}})";
const char* registerReply = R"({"data":{"created":true},"metadata":{"retained":true}})";

Json::Value credentials(const std::string& email, const std::string& password)
{
    Json::Value fields(Json::objectValue);
    fields["email"] = email;
    fields["password"] = password;
    return fields;
}

bool posted(const std::string& path, const Json::Value& expected)
{
    CHECK(captured.method == "POST" && captured.url == base + path);
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedVerbose && !usedMime && !usedHeaderCallback && detached());
    Json::Value body;
    std::string errors;
    std::istringstream input(captured.payload);
    CHECK(Json::parseFromStream(Json::CharReaderBuilder(), input, &body, &errors) && body == expected);
    return true;
}

bool requestsAndReuse(AccountClient& sdk)
{
    const std::string email = "fixture+one@example.invalid";
    const std::string password("a\0b\"\n", 5);
    const std::string registerPath = "participants/register?api_key=fixture%26key";
    Json::Value fields = credentials(email, password);
    fields["enabled"] = false;
    fields["extension"]["items"].append(Json::Value());
    const Json::Value original(fields);

    response = loginReply;
    const auto before = transfers;
    CHECK(sdk.login_oa_user(email, password) == 0 && transfers == before + 1);
    CHECK(posted("login", credentials(email, password)));
    CHECK(sdk.raw() == loginReply && sdk.get_json_resp()["token"] == "fixture-result");
    CHECK(sdk.get_json_resp()["user"]["extra"][0].isNull() && sdk.get_json_resp()["metadata"]["retained"] == true);

    const Json::Value previousUser(sdk.get_json_resp()["user"]);
    status = 201; response = registerReply;
    CHECK(sdk.register_oa_participant(sdk.get_json_resp()["user"]) == 0 && transfers == before + 2);
    CHECK(posted(registerPath, previousUser));
    CHECK(sdk.raw() == registerReply && sdk.get_json_resp()["data"]["created"] == true);
    CHECK(sdk.get_json_resp()["metadata"]["retained"] == true && !sdk.get_json_resp().isMember("token"));

    // Both strings can refer to the response buffer cleared by the next call.
    const Json::Value previousStrings = credentials(sdk.raw(), sdk.raw());
    status = 200; response = loginReply;
    CHECK(sdk.login_oa_user(sdk.raw(), sdk.raw()) == 0 && transfers == before + 3);
    CHECK(posted("login", previousStrings));

    response = registerReply;
    CHECK(sdk.register_oa_participant(fields) == 0 && transfers == before + 4);
    CHECK(fields == original && posted(registerPath, original));
    const Json::Value empty(Json::objectValue);
    CHECK(sdk.create_oa_participant(empty) == 0 && transfers == before + 5);
    CHECK(posted("participants?api_key=fixture%26key", empty));
    return true;
}

bool validation(AccountClient& sdk)
{
    AccountClient keyless("", true);
    response = loginReply;
    const auto before = transfers;
    CHECK(keyless.login_oa_user("e", "p") == 0 && posted("login", credentials("e", "p")));
    CHECK(keyless.register_oa_participant(Json::Value(Json::objectValue)) == CRoute4Me::ERR_PARAM);
    CHECK(keyless.raw().empty() && keyless.get_json_resp().isNull());
    CHECK(sdk.login_oa_user("", "p") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.login_oa_user("e", "") == CRoute4Me::ERR_PARAM);
    for (const auto& invalid : {Json::Value(), Json::Value(false), Json::Value("fields"), Json::Value(Json::arrayValue)})
        CHECK(sdk.register_oa_participant(invalid) == CRoute4Me::ERR_PARAM_TP);
    CHECK(transfers == before + 1 && sdk.raw().empty() && sdk.get_json_resp().isNull());
    return true;
}

bool logoutRequests(AccountClient& sdk)
{
    const std::string cookie = "oa_session=fixture%2Bvalue; theme=dark";
    const std::vector<std::string> cookie_headers = {"Accept: application/json", "Cookie: " + cookie};
    // Reuse the client's prior response buffer as input. Logout clears it before transport.
    status = 200;
    response = cookie;
    CHECK(sdk.login_oa_user("e", "p") == CRoute4Me::ERR_JSON && sdk.raw() == cookie);
    response = R"({"status":"logout","extra":{"enabled":false}})";
    const auto first = transfers;
    CHECK(sdk.logout_oa_user(sdk.raw()) == 0 && transfers == first + 1);
    CHECK(captured.method == "GET" && captured.url == base + "logout" && captured.payload.empty());
    CHECK(captured.headers == cookie_headers && !usedVerbose && !usedMime && !usedHeaderCallback && detached());
    CHECK(sdk.raw() == response && sdk.get_json_resp()["extra"]["enabled"] == false);

    AccountClient keyless("", true);
    for (long code : {200L, 204L}) {
        status = code; response.clear();
        CHECK(keyless.logout_oa_user(cookie) == 0 && captured.headers == cookie_headers);
        CHECK(keyless.raw().empty() && keyless.get_json_resp().isNull() && !usedVerbose && detached());
        CHECK(sdk.logout_oa_user() == 0 && captured.headers == std::vector<std::string>{"Accept: application/json"});
        CHECK(sdk.raw().empty() && sdk.get_json_resp().isNull() && !usedVerbose && detached());
    }

    status = 200;
    response = loginReply;
    CHECK(sdk.login_oa_user("e", "p") == 0 && posted("login", credentials("e", "p")));
    const auto before_invalid = transfers;
    for (int c = 0; c <= 127; ++c) {
        if (c >= 32 && c != 127) continue;
        CHECK(sdk.logout_oa_user(cookie + static_cast<char>(c)) == CRoute4Me::ERR_PARAM);
        CHECK(sdk.get_err_msg().find("fixture") == std::string::npos);
    }
    CHECK(transfers == before_invalid && sdk.raw().empty() && sdk.get_json_resp().isNull());

    struct Failure { long status; const char* body; int error; };
    redirectUrl = "https://other.example.invalid/";
    for (const auto& f : {Failure{302, "", CRoute4Me::ERR_HTTP}, Failure{401, "denied", CRoute4Me::ERR_HTTP},
                          Failure{200, "not-json", CRoute4Me::ERR_JSON},
                          Failure{200, R"({"errors":["fixture failure"]})", CRoute4Me::ERR_API}}) {
        status = f.status; response = f.body;
        const auto before = transfers;
        CHECK(sdk.logout_oa_user(cookie) == f.error && transfers == before + 1);
        CHECK(captured.url == base + "logout" && captured.headers == cookie_headers);
        CHECK(sdk.get_err_msg().find("fixture") == std::string::npos && !usedVerbose && detached());
    }
    status = 200; response = "false";
    return sdk.logout_oa_user() == 0 && sdk.get_json_resp().isBool() && !sdk.get_json_resp().asBool();
}

bool failures(AccountClient& sdk)
{
    struct Failure { bool login; long http; const char* reply; int code; };
    const Json::Value fields(Json::objectValue);
    redirectUrl = base + "redirect-target";
    for (const auto& failure : {
            Failure{true, 307, "redirect", CRoute4Me::ERR_HTTP},
            Failure{false, 307, "redirect", CRoute4Me::ERR_HTTP},
            Failure{true, 200, R"({"token":"fixture"})", CRoute4Me::ERR_JSON},
            Failure{true, 200, R"({"user":[],"token":"fixture"})", CRoute4Me::ERR_JSON},
            Failure{true, 200, R"({"user":{}})", CRoute4Me::ERR_JSON},
            Failure{true, 200, R"({"user":{},"token":1})", CRoute4Me::ERR_JSON},
            Failure{true, 200, R"({"user":{},"user":{},"token":"fixture"})", CRoute4Me::ERR_JSON},
            Failure{false, 200, R"({"data":[]})", CRoute4Me::ERR_JSON},
            Failure{false, 200, R"({"data":{}} trailing)", CRoute4Me::ERR_JSON},
            Failure{true, 200, R"({"errors":["invalid"]})", CRoute4Me::ERR_API},
            Failure{false, 422, R"({"errors":["invalid"]})", CRoute4Me::ERR_HTTP}}) {
        const auto before = transfers;
        response = failure.reply; status = failure.http;
        const int result = failure.login ? sdk.login_oa_user("e", "p") : sdk.register_oa_participant(fields);
        CHECK(result == failure.code && transfers == before + 1 && sdk.raw() == response);
        CHECK(!usedVerbose && detached());
        if (failure.code == CRoute4Me::ERR_HTTP) CHECK(sdk.get_json_resp().isNull());
        if (failure.code == CRoute4Me::ERR_API) CHECK(sdk.get_json_resp()["errors"][0] == "invalid");
    }
    return true;
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        AccountClient sdk("fixture&key", true);
        passed = requestsAndReuse(sdk) && validation(sdk) && failures(sdk) && logoutRequests(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
