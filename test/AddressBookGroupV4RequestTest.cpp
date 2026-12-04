#include "SimulatedCurl.h"

#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
const std::string endpoint = "https://api.route4me.com/api.v4/address_book_group.php?api_key=a%26b";

bool matches(const char* method, const std::string& suffix, const Json::Value& expected = Json::Value(),
             const std::string& base = endpoint)
{
    if (captured.method != method || captured.url != base + suffix || !detached() ||
        captured.headers != std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"})
        return false;
    if (expected.isNull())
        return captured.payload.empty();
    std::istringstream input(captured.payload);
    Json::Value actual;
    std::string errors;
    return Json::parseFromStream(Json::CharReaderBuilder(), input, &actual, &errors) && actual == expected;
}

bool checkSearch(CRoute4Me& sdk)
{
    const std::string contacts = "https://api.route4me.com/api/address_book/get_search_group_addresses.php?api_key=a%26b";
    const std::string search = "https://api.route4me.com/api.v4/address_book.php?api_key=a%26b";
    Json::Value fields(Json::arrayValue);
    fields.append("address_id");
    fields.append("address_alias");
    Json::Value body(Json::objectValue);
    body["group_id"] = "group /&";
    body["fields"] = fields;
    response = R"({"results":[{"address_id":73}]})";
    if (sdk.get_address_book_group_contacts_v4("group /&", fields) != 0 ||
        !matches("POST", "", body, contacts) || sdk.get_json_resp()["results"][0]["address_id"] != 73 ||
        fields != body["fields"])
        return false;
    Json::Value selection(Json::objectValue);
    selection["filter"]["filters"][0]["value"] = Json::Value();
    selection["filter"]["filters"][0]["enabled"] = false;
    selection["fields"] = fields;
    selection["offset"] = 0;
    selection["limit"] = 10;
    const auto original = selection;
    if (sdk.search_address_book_groups_v4(selection, "835 & 1") != 0 ||
        !matches("POST", "&app_version=835%20%26%201", original, search) || selection != original ||
        sdk.search_address_book_groups_v4(selection) != 0 || !matches("POST", "", original, search))
        return false;
    auto before = transfers;
    selection["address_1"] = "a contact field";
    if (sdk.search_address_book_groups_v4(selection) != CRoute4Me::ERR_PARAM ||
        sdk.search_address_book_groups_v4(body) != CRoute4Me::ERR_PARAM_TP ||
        sdk.get_address_book_group_contacts_v4("", fields) != CRoute4Me::ERR_PARAM)
        return false;
    fields.append(false);
    if (sdk.get_address_book_group_contacts_v4("group", fields) != CRoute4Me::ERR_PARAM_TP || transfers != before)
        return false;
    status = 406;
    if (sdk.search_address_book_groups_v4(original) != CRoute4Me::ERR_HTTP || !sdk.get_json_resp().isNull())
        return false;
    status = 200;
    response = R"({"results":[]})";
    return sdk.get_address_book_group_contacts_v4("group", body["fields"]) == 0 &&
           sdk.get_json_resp()["results"].empty() && transfers == before + 2 && detached();
}

bool checkCustomFieldLookup(CRoute4Me& sdk)
{
    Json::Value group(Json::objectValue);
    group["group_name"] = "Gold customers";
    group["group_color"] = "92e1c0";
    group["filter"]["condition"] = "OR";
    auto& rule = group["filter"]["rules"][0];
    rule["field"] = "custom_data.tier";
    rule["id"] = "custom_data.tier";
    rule["operator"] = "contains";
    rule["value"] = "gold";
    response = R"({"group_id":"saved-group"})";
    if (sdk.create_address_book_group_v4(group) != 0 || !matches("POST", "", group))
        return false;
    const auto id = sdk.get_json_resp()["group_id"].asString();
    Json::Value lookup(Json::objectValue);
    lookup["fields"].append("address_id");
    lookup["group_id"] = id;
    response = R"({"results":[[5000000000],[12]]})";
    if (sdk.get_address_book_group_contacts_v4(id.c_str(), lookup["fields"]) != 0 ||
        !matches("POST", "", lookup, "https://api.route4me.com/api/address_book/get_search_group_addresses.php?api_key=a%26b"))
        return false;
    const auto contacts = sdk.get_json_resp();
    response = R"({"status":true})";
    Json::Value deletion(Json::objectValue);
    deletion["group_id"] = id;
    return sdk.delete_address_book_group_v4(id.c_str()) == 0 && matches("DELETE", "", deletion) &&
           sdk.get_json_resp()["status"] == true && contacts["results"][0][0].asInt64() == 5000000000LL &&
           contacts["results"][1][0] == 12;
}

bool checkGroups(CRoute4Me& sdk)
{
    const char* id = "team /&+";
    Json::Value group(Json::objectValue);
    group["group_name"] = "Receiving";
    group["filter"]["filters"][0]["enabled"] = false;
    group["filter"]["filters"][0]["value"] = Json::Value();
    group["member_id"] = Json::Int64(5000000000LL);
    const auto original = group;
    response = R"({"group_id":"new"})";
    if (sdk.create_address_book_group_v4(group) != 0 || !matches("POST", "", original) ||
        group != original || sdk.get_json_resp()["group_id"] != "new")
        return false;

    Json::Value update = group;
    update["group_id"] = "old";
    auto expected = group;
    expected["group_id"] = id;
    if (sdk.update_address_book_group_v4(id, update) != 0 || !matches("PUT", "", expected) ||
        update["group_id"] != "old")
        return false;
    Json::Value deletion(Json::objectValue);
    deletion["group_id"] = id;
    if (sdk.delete_address_book_group_v4(id) != 0 || !matches("DELETE", "", deletion) ||
        sdk.get_address_book_group_v4(id) != 0 || !matches("GET", "&group_id=team%20%2F%26%2B"))
        return false;
    response = R"([{"group_id":"page"}])";
    if (sdk.get_address_book_groups_v4(20, 10) != 0 || !matches("GET", "&limit=10&offset=20") ||
        sdk.get_json_resp()[0]["group_id"] != "page")
        return false;

    const auto before = transfers;
    if (sdk.get_address_book_groups_v4(-1, 10) != CRoute4Me::ERR_PARAM ||
        sdk.get_address_book_groups_v4(0, 0) != CRoute4Me::ERR_PARAM ||
        sdk.get_address_book_group_v4(nullptr) != CRoute4Me::ERR_PARAM ||
        sdk.update_address_book_group_v4("", group) != CRoute4Me::ERR_PARAM ||
        sdk.delete_address_book_group_v4("") != CRoute4Me::ERR_PARAM ||
        sdk.create_address_book_group_v4(Json::Value()) != CRoute4Me::ERR_PARAM_TP ||
        sdk.update_address_book_group_v4(id, Json::Value(Json::arrayValue)) != CRoute4Me::ERR_PARAM_TP ||
        transfers != before)
        return false;
    status = 404;
    response = R"({"message":"missing"})";
    if (sdk.get_address_book_group_v4(id) != CRoute4Me::ERR_HTTP ||
        sdk.get_raw_resp() != response || !sdk.get_json_resp().isNull())
        return false;
    status = 200;
    response = "invalid JSON";
    if (sdk.delete_address_book_group_v4(id) != CRoute4Me::ERR_JSON)
        return false;
    response = "[]";
    return sdk.get_address_book_groups_v4(0, 1) == 0 && matches("GET", "&limit=1&offset=0") &&
           sdk.get_json_resp().isArray() && transfers == before + 3;
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("a&b");
        passed = checkGroups(sdk) && checkSearch(sdk) && checkCustomFieldLookup(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "V4 address book group request or response check failed\n";
    return passed ? 0 : 1;
}
