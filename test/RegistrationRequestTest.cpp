#include "SimulatedCurl.h"
#include <iostream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)

Json::Value webinarForm()
{
    Json::Value fields(Json::objectValue);
    fields["email_address"] = "example+test@example.invalid";
    fields["first_name"] = "Caf\xc3\xa9 &";
    fields["last_name"] = "Example";
    fields["phone_number"] = "+1 555";
    fields["company_name"] = "Demo";
    fields["member_id"] = "5000000000";
    fields["webiinar_date"] = "2026-12-04 12:00+00:00";
    return fields;
}

bool headers()
{
    CHECK(captured.method == "POST" && !usedMime && !usedHeaderCallback && detached());
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/x-www-form-urlencoded", "Accept: application/json"}));
    return true;
}

bool requests(CRoute4Me& sdk)
{
    Json::Value form(Json::objectValue);
    form["strEmail"] = "example+test@example.invalid";
    form["strFirstName"] = "Caf\xc3\xa9 &";
    form["strPassword_1"] = "dummy +&=";
    form["strPassword_2"] = "different"; // The SDK must not repeat or change caller values.
    form["chkTerms"] = "0";
    form["empty"] = "";
    const auto original = form;
    response = "{\"status\":true,\"member_id\":5000000000,\"extension\":null}";
    auto before = transfers;
    CHECK(sdk.register_account(form) == 0 && transfers == before + 1 && form == original && headers());
    CHECK(captured.url == "https://api.route4me.com/actions/register_action.php?api_key=key%26value");
    CHECK(captured.payload == "chkTerms=0&empty=&format=json&strEmail=example%2Btest%40example.invalid&strFirstName=Caf%C3%A9%20%26&strPassword_1=dummy%20%2B%26%3D&strPassword_2=different");
    CHECK(sdk.get_json_resp()["member_id"].asUInt64() == 5000000000ULL && sdk.get_json_resp().isMember("extension"));
    CHECK(sdk.get_raw_resp() == response);
    Json::Value options(Json::objectValue);
    options["plan"] = "plan +&";
    options["member_type"] = Json::UInt64(18446744073709551615ULL);
    options["api_key"] = Json::Value(Json::arrayValue);
    options["extension"] = 1e31;
    const auto originalOptions = options;
    CHECK(sdk.register_account(form, options) == 0 && form == original && options == originalOptions);
    CHECK(captured.url.find("api_key=key%26value&extension=") != std::string::npos);
    CHECK(captured.url.find("%2B") != std::string::npos);
    CHECK(captured.url.find("&member_type=18446744073709551615&plan=plan%20%2B%26") != std::string::npos);
    CHECK(captured.url.find('+') == std::string::npos);
    Json::Value minimal(Json::objectValue);
    minimal["extra &"] = std::string("a\0b", 3);
    CHECK(sdk.register_account(minimal) == 0 && captured.payload == "extra%20%26=a%00b&format=json");
    CRoute4Me noKey("");
    CHECK(noKey.register_account(Json::Value(Json::objectValue)) == 0);
    CHECK(captured.url == "https://api.route4me.com/actions/register_action.php" && captured.payload == "format=json");

    const auto webinar = webinarForm();
    before = transfers;
    CHECK(sdk.register_for_webinar(webinar) == 0 && transfers == before + 1 && webinar == webinarForm() && headers());
    CHECK(captured.url == "https://api.route4me.com/actions/webinar_register.php?api_key=key%26value");
    CHECK(captured.payload == "company_name=Demo&email_address=example%2Btest%40example.invalid&first_name=Caf%C3%A9%20%26&last_name=Example&member_id=5000000000&phone_number=%2B1%20555&webiinar_date=2026-12-04%2012%3A00%2B00%3A00");
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    const Json::Value object(Json::objectValue);
    for (const auto& invalid : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"), Json::Value(Json::arrayValue)}) {
        CHECK(sdk.register_account(invalid) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.register_account(object, invalid) == CRoute4Me::ERR_SYNTAX);
        CHECK(sdk.register_for_webinar(invalid) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const auto& invalid : {Json::Value(), Json::Value(1), Json::Value(true), object, Json::Value(Json::arrayValue)}) {
        Json::Value form(object), webinar(webinarForm());
        form["extra"] = invalid;
        webinar["extra"] = invalid;
        CHECK(sdk.register_account(form) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.register_for_webinar(webinar) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const char* name : {"email_address", "first_name", "last_name", "phone_number", "company_name", "member_id", "webiinar_date"}) {
        auto form = webinarForm();
        form.removeMember(name);
        CHECK(sdk.register_for_webinar(form) == CRoute4Me::ERR_PARAM);
    }
    for (const auto& invalid : {Json::Value(), Json::Value("xml"), Json::Value(1)}) {
        Json::Value form(object);
        form["format"] = invalid;
        CHECK(sdk.register_account(form) == CRoute4Me::ERR_PARAM);
    }
    Json::Value options(object);
    options["plan"] = 1;
    CHECK(sdk.register_account(object, options) == CRoute4Me::ERR_PARAM_TP);
    options = object; options["member_type"] = 1.0;
    CHECK(sdk.register_account(object, options) == CRoute4Me::ERR_PARAM_TP);
    options = object; options["extension"] = object;
    CHECK(sdk.register_account(object, options) == CRoute4Me::ERR_PARAM_TP);
    Json::Value form(object);
    form["extra"] = "escape-failure";
    CHECK(sdk.register_account(form) == CRoute4Me::ERR_CURL);
    form = object; form["escape-failure"] = "value";
    CHECK(sdk.register_account(form) == CRoute4Me::ERR_CURL);
    auto webinar = webinarForm(); webinar["first_name"] = "escape-failure";
    CHECK(sdk.register_for_webinar(webinar) == CRoute4Me::ERR_CURL);
    CRoute4Me badKey("escape-failure");
    CHECK(badKey.register_account(object) == CRoute4Me::ERR_CURL);
    CHECK(badKey.register_for_webinar(webinarForm()) == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    const Json::Value form(Json::objectValue);
    const auto webinar = webinarForm();
    for (bool account : {true, false}) {
        auto call = [&] { return account ? sdk.register_account(form) : sdk.register_for_webinar(webinar); };
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{307, "{}", CRoute4Me::ERR_HTTP}, Failure{403, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "not JSON", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"status\":true,\"status\":false}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = "{\"status\":true,\"stale\":true}";
            CHECK(call() == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call() == failure.error && transfers == before + 1);
            CHECK(!sdk.get_json_resp().isMember("stale") && sdk.get_raw_resp() == response && detached());
        }
        status = 200;
        for (const char* invalid : {"{}", "[]", "{\"status\":null}", "{\"status\":1}", "{\"status\":\"true\"}"}) {
            response = invalid;
            CHECK(call() == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response && detached());
        }
        response = "{}";
        CHECK(call() == CRoute4Me::ERR_JSON && !sdk.get_json_resp().isMember("status"));
        response = "{\"status\":false,\"message\":\"rejected\"}";
        CHECK(call() == CRoute4Me::ERR_API && sdk.get_json_resp()["message"] == "rejected");
        response = "{\"status\":true}";
        transferResult = CURLE_RECV_ERROR;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call() == 0 && headers());
    }
    CHECK(sdk.create_team_user(form) == 0 && captured.payload == "{}\n");
    CHECK(captured.headers[0] == "Content-Type: application/json");
    Member member{};
    member.email = "example@example.invalid";
    member.password1 = "dummy";
    member.format = "json";
    CHECK(sdk.authenticate_user(&member) == 0 && usedMime && captured.headers.empty() && detached());
    CHECK(sdk.get_subusers() == 0 && captured.method == "GET" && captured.payload.empty() && captured.headers.empty());
    return sdk.register_for_webinar(webinar) == 0 && headers();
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
