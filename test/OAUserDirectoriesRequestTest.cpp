#include "SimulatedCurl.h"

#include <array>
#include <functional>
#include <iostream>
#include <limits>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "OA directory check failed at line " << __LINE__ << ": " << #expr << '\n'; return false; } } while (false)
class DirectoryClient : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    const std::string& raw_response_ref() const { return m_raw_resp; }
};

const std::string base = "https://oa.route4me.com/api/v1/user/";
const char* listReply = R"({"data":[{"user_id":"same","timezone":null},{"user_id":"same","timezone":null}],"meta":{"next":"opaque","wide":18446744073709551615},"extra":null})";
const char* itemReply = R"({"data":{"user_id":"item","timezone":null},"meta":{"next":"opaque","wide":18446744073709551615},"extra":null})";

bool matches(const std::string& path, const std::string& options = "")
{
    return captured.method == "GET" && captured.payload.empty() &&
        captured.url == base + path + "?api_key=key%26value" + options &&
        captured.headers == std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} &&
        !usedHeaderCallback && !usedMime && detached();
}

bool directoryRequests(CRoute4Me& sdk)
{
    struct Request { std::function<int()> call; const char* path; bool item; };
    const std::array<Request, 9> requests{{
        {[&] { return sdk.get_oa_user_admins(); }, "admins", false},
        {[&] { return sdk.get_oa_active_user_admins(); }, "admins/active", false},
        {[&] { return sdk.get_oa_user_admin("id"); }, "admins/id", true},
        {[&] { return sdk.get_oa_user_affiliates(); }, "affiliates", false},
        {[&] { return sdk.get_oa_active_user_affiliates(); }, "affiliates/active", false},
        {[&] { return sdk.get_oa_user_affiliate("id"); }, "affiliates/id", true},
        {[&] { return sdk.get_oa_plain_participants(); }, "participants/plain", false},
        {[&] { return sdk.get_oa_inactive_participants(); }, "participants/non-active", false},
        {[&] { return sdk.get_oa_participant("id"); }, "participants/id", true}
    }};
    for (const auto& request : requests) {
        response = request.item ? itemReply : listReply;
        const auto before = transfers;
        CHECK(request.call() == 0 && transfers == before + 1 && matches(request.path));
        CHECK(sdk.get_raw_resp() == response);
        const auto& reply = sdk.get_json_resp();
        CHECK(reply["meta"]["next"] == "opaque" && reply["meta"]["wide"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
        CHECK(reply.isMember("extra") && reply["extra"].isNull());
        if (request.item) CHECK(reply["data"]["timezone"].isNull());
        else CHECK(reply["data"].size() == 2 && reply["data"][0] == reply["data"][1]);
        response = request.item ? "{\"data\":{}}" : "{\"data\":[]}";
        CHECK(request.call() == 0 && matches(request.path) && sdk.get_json_resp()["data"].empty());
    }
    return true;
}

bool pagination(CRoute4Me& sdk)
{
    response = listReply;
    const Json::Int64 large = std::numeric_limits<Json::Int64>::max();
    CHECK(sdk.get_oa_user_affiliates(-1) == 0 && matches("affiliates"));
    CHECK(sdk.get_oa_user_affiliates(0) == 0 && matches("affiliates", "&limit=0"));
    CHECK(sdk.get_oa_user_affiliates(large) == 0 && matches("affiliates", "&limit=9223372036854775807"));
    CHECK(sdk.get_oa_plain_participants(-1, -1) == 0 && matches("participants/plain"));
    CHECK(sdk.get_oa_plain_participants(0, 0) == 0 && matches("participants/plain", "&limit=0&offset=0"));
    CHECK(sdk.get_oa_plain_participants(large, large) == 0 &&
        matches("participants/plain", "&limit=9223372036854775807&offset=9223372036854775807"));
    CHECK(sdk.get_oa_plain_participants(5, -1) == 0 && matches("participants/plain", "&offset=5"));
    CHECK(sdk.get_oa_plain_participants(-1, 7) == 0 && matches("participants/plain", "&limit=7"));
    const auto before = transfers;
    CHECK(sdk.get_oa_user_affiliates(-2) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_oa_plain_participants(-2, -1) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_oa_plain_participants(-1, -2) == CRoute4Me::ERR_PARAM);
    CHECK(transfers == before && sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    return sdk.get_oa_plain_participants() == 0 && sdk.get_err_code() == 0 && matches("participants/plain");
}

bool itemIdentifiers(DirectoryClient& sdk)
{
    using ItemCall = int (CRoute4Me::*)(const std::string&);
    struct Item { ItemCall call; const char* path; };
    const std::array<Item, 3> items{{
        {&CRoute4Me::get_oa_user_admin, "admins/"},
        {&CRoute4Me::get_oa_user_affiliate, "affiliates/"},
        {&CRoute4Me::get_oa_participant, "participants/"}
    }};
    const std::string id = "caf\xc3\xa9 /&+?", original(id);
    for (const auto& item : items) {
        response = itemReply;
        CHECK((sdk.*item.call)(id) == 0 && id == original && matches(std::string(item.path) + "caf%C3%A9%20%2F%26%2B%3F"));
        CHECK((sdk.*item.call)(std::string("x\0y", 3)) == 0 && matches(std::string(item.path) + "x%00y"));
        // Exercise a protected-buffer alias; the public accessor returns a copy.
        response = "previous /";
        CHECK(sdk.export_route_v5("seed") == 0);
        response = itemReply;
        CHECK((sdk.*item.call)(sdk.raw_response_ref()) == 0 && matches(std::string(item.path) + "previous%20%2F"));
        const auto before = transfers;
        CHECK((sdk.*item.call)("") == CRoute4Me::ERR_PARAM && transfers == before);
        CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    }
    return true;
}

bool responseShapesAndRecovery(CRoute4Me& sdk)
{
    response = itemReply;
    CHECK(sdk.get_oa_user_admins() == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response);
    response = listReply;
    CHECK(sdk.get_oa_user_admin("id") == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response);
    response = "{}";
    CHECK(sdk.get_oa_inactive_participants() == CRoute4Me::ERR_JSON && sdk.get_json_resp().empty());
    status = 503; response = itemReply;
    CHECK(sdk.get_oa_participant("id") == CRoute4Me::ERR_HTTP && sdk.get_raw_resp() == response);
    status = 200;
    CHECK(sdk.get_oa_participant("id") == 0 && sdk.get_err_code() == 0 && matches("participants/id"));
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    response = listReply;
    return sdk.get_oa_active_user_affiliates() == 0 && matches("affiliates/active");
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        DirectoryClient sdk("key&value");
        passed = directoryRequests(sdk) && pagination(sdk) && itemIdentifiers(sdk) && responseShapesAndRecovery(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
