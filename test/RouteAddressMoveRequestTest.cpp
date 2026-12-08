#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "Route address move check failed on line " << __LINE__ << '\n'; return false; } } while (false)

bool capturedMove(const std::string& encodedID, const Json::Value& expected)
{
    const std::vector<std::string> headers{"Content-Type: application/json", "Accept: application/json"};
    CHECK(captured.method == "PUT" && captured.headers == headers);
    CHECK(captured.url == "https://api.route4me.com/api.v4/route.php?api_key=key%26value&route_id=" + encodedID);
    CHECK(!usedVerbose && !usedMime && !usedHeaderCallback && detached());
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value body;
    std::string errors;
    std::istringstream input(captured.payload);
    return Json::parseFromStream(reader, input, &body, &errors) && body == expected;
}

bool exercise()
{
    CRoute4Me sdk("key&value", true);
    Json::Value route(Json::objectValue), first, second;
    first["route_destination_id"] = std::numeric_limits<Json::UInt64>::max();
    first["sequence_no"] = 2;
    first["is_depot"] = false;
    first["notes"].append(Json::Value());
    second["route_destination_id"] = "00000000000000000042";
    second["sequence_no"] = 0;
    second["is_depot"] = true;
    route["addresses"].append(first);
    route["addresses"].append(second);
    route["addresses"].append(first);
    route["extension"]["labels"].append("same");
    route["extension"]["labels"].append("same");
    route["extension"]["unicode"] = std::string("caf\xc3\xa9\0end", 9);
    const Json::Value original(route);
    response = R"({"route_id":"updated","addresses":[{"id":18446744073709551615}],"extra":{"value":null}})";
    auto before = transfers;
    CHECK(sdk.move_addresses_from_route("r /+?%&", route) == 0);
    CHECK(transfers == before + 1 && capturedMove("r%20%2F%2B%3F%25%26", original));
    CHECK(route == original && sdk.get_raw_resp() == response);
    CHECK(sdk.get_json_resp()["addresses"][0]["id"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
    const Json::Value previous = sdk.get_json_resp();
    CHECK(sdk.move_addresses_from_route("", sdk.get_json_resp()) == 0 && capturedMove("", previous));
    Json::Value empty(Json::objectValue);
    response = "{}";
    CHECK(sdk.move_addresses_from_route("id", empty) == 0 && capturedMove("id", empty));

    before = transfers;
    for (const auto& bad : {Json::Value(), Json::Value(3), Json::Value("text"), Json::Value(Json::arrayValue)})
        CHECK(sdk.move_addresses_from_route("id", bad) == CRoute4Me::ERR_PARAM_TP);
    CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    CRoute4Me noKey("");
    CHECK(noKey.move_addresses_from_route("id", route) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.move_addresses_from_route("escape-failure", route) == CRoute4Me::ERR_CURL);
    CHECK(transfers == before);
    for (const int code : {301, 302, 303, 307, 308, 403, 500}) {
        status = code;
        redirectUrl = "https://api.route4me.com/next";
        before = transfers;
        CHECK(sdk.move_addresses_from_route("id", route) == CRoute4Me::ERR_HTTP);
        CHECK(transfers == before + 1 && sdk.get_raw_resp() == response && detached());
    }
    redirectUrl.clear();
    status = 200;
    for (const char* invalid : {"{", "{} trailing", R"({"id":1,"id":2})", "[]", "null"}) {
        response = invalid;
        CHECK(sdk.move_addresses_from_route("id", route) == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response);
    }
    response.clear();
    CHECK(sdk.move_addresses_from_route("id", route) == CRoute4Me::ERR_CURL_EMPTY);
    response = R"({"errors":["move denied"],"extra":true})";
    CHECK(sdk.move_addresses_from_route("id", route) == CRoute4Me::ERR_API && sdk.get_json_resp()["extra"].asBool());
    transferResult = CURLE_RECV_ERROR;
    CHECK(sdk.move_addresses_from_route("id", route) == CRoute4Me::ERR_CURL_RESP && detached());
    transferResult = CURLE_OK;
    response = R"({"route_id":"recovered"})";
    return sdk.move_addresses_from_route("id", route) == 0 && sdk.get_err_code() == 0 &&
           sdk.get_err_msg().empty() && sdk.get_json_resp()["route_id"] == "recovered" && capturedMove("id", original);
}
}

int main()
{
    CRoute4Me::init();
    const bool passed = exercise();
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
