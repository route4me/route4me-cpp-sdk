#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "Member contact check failed at line " << __LINE__ << '\n'; return false; } } while (false)

bool matches(const Json::Value& contact, const char* memberId)
{
    const std::string base = "https://api.route4me.com/api.v4/address_book.php?api_key=fixture%26key&member_id=";
    CHECK(captured.method == "POST" && captured.url == base + memberId);
    CHECK(captured.headers.empty() && !usedMime && !usedVerbose && detached());
    CHECK(captured.payload == Json::FastWriter().write(contact));
    return true;
}

bool requests(CRoute4Me& sdk)
{
    Json::Value contact(Json::objectValue);
    contact["address_alias"] = "Offline / & +";
    contact["address_custom_data"]["enabled"] = false;
    contact["address_custom_data"]["values"].append(Json::Value());
    contact["address_custom_data"]["values"].append(std::string("a\0b", 3));
    struct Member { Json::Value id; const char* decimal; };
    for (const auto& member : {Member{Json::Int64(5000000000LL), "5000000000"},
                               Member{std::numeric_limits<Json::UInt64>::max(), "18446744073709551615"}}) {
        contact["member_id"] = member.id;
        const Json::Value original(contact);
        Json::Value created(contact);
        created["address_id"] = 12;
        created["extension"] = Json::Value();
        status = 201; response = Json::FastWriter().write(created);
        const auto before = transfers;
        CHECK(sdk.create_address_book_contact_for_member_v4(contact) == 0 && transfers == before + 1);
        CHECK(contact == original && matches(original, member.decimal));
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["address_id"] == 12);
        CHECK(sdk.get_json_resp()["member_id"].asUInt64() == member.id.asUInt64() && sdk.get_json_resp().isMember("extension"));
    }
    // The next request can take its contact directly from the prior SDK response.
    const Json::Value prior(sdk.get_json_resp());
    const auto before = transfers;
    CHECK(sdk.create_address_book_contact_for_member_v4(sdk.get_json_resp()) == 0 && transfers == before + 1);
    CHECK(matches(prior, "18446744073709551615"));
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (const auto& invalid : {Json::Value(), Json::Value(false), Json::Value(Json::arrayValue)})
        CHECK(sdk.create_address_book_contact_for_member_v4(invalid) == CRoute4Me::ERR_SYNTAX);
    Json::Value contact(Json::objectValue);
    CHECK(sdk.create_address_book_contact_for_member_v4(contact) == CRoute4Me::ERR_PARAM);
    for (const auto& id : {Json::Value(-1), Json::Value(0), Json::Value(Json::UInt64(0))}) {
        contact["member_id"] = id;
        CHECK(sdk.create_address_book_contact_for_member_v4(contact) == CRoute4Me::ERR_PARAM);
    }
    for (const auto& id : {Json::Value(), Json::Value("1"), Json::Value(true), Json::Value(1.0),
                           Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
        contact["member_id"] = id;
        CHECK(sdk.create_address_book_contact_for_member_v4(contact) == CRoute4Me::ERR_PARAM_TP);
    }
    CHECK(transfers == before && detached());
    return true;
}

bool failuresAndRecovery(CRoute4Me& sdk)
{
    Json::Value contact(Json::objectValue);
    contact["member_id"] = 1;
    struct Failure { long http; const char* body; int error; };
    for (const auto& failure : {Failure{307, "redirect", CRoute4Me::ERR_HTTP},
            Failure{403, R"({"message":"denied"})", CRoute4Me::ERR_HTTP},
            Failure{200, R"({"address_id":1,"address_id":2})", CRoute4Me::ERR_JSON},
            Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
            Failure{200, R"({"errors":["invalid"],"extra":true})", CRoute4Me::ERR_API}}) {
        response = failure.body; status = failure.http;
        const auto before = transfers;
        CHECK(sdk.create_address_book_contact_for_member_v4(contact) == failure.error && transfers == before + 1);
        CHECK(matches(contact, "1") && sdk.get_raw_resp() == response);
        if (failure.error == CRoute4Me::ERR_API)
            CHECK(sdk.get_json_resp()["extra"] == true);
        else
            CHECK(sdk.get_json_resp().isNull());
    }
    response = R"({"address_id":6,"member_id":1})"; status = 200;
    CHECK(sdk.create_address_book_contact_for_member_v4(contact) == 0 && matches(contact, "1"));
    CHECK(sdk.get_json_resp()["address_id"] == 6 && !sdk.get_json_resp().isMember("errors"));
    return true;
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("fixture&key", true);
        passed = requests(sdk) && validation(sdk) && failuresAndRecovery(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
