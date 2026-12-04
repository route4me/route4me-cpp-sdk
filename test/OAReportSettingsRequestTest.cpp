#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "Report settings check failed at line " << __LINE__ << '\n'; return false; } } while (false)

bool check(CRoute4Me& sdk)
{
    const std::string url = "https://oa.route4me.com/api/v1/report/settings/?api_key=key%26value";
    const std::string byUser = url + "&user_id=u%2F%20%26";
    Json::Value body(Json::objectValue);
    body["user_id"] = "u/ &";
    body["settings"]["enabled"] = false;
    body["description"] = "";
    body["extra"] = Json::Value();
    const auto original = body;
    response = R"({"settings":{"enabled":false},"user_id":"u/ &","created_at":5000000000})";
    CHECK(sdk.create_oa_report_settings(body) == 0 && body == original && captured.method == "POST" && captured.url == url);
    std::istringstream payload(captured.payload);
    Json::Value sent;
    std::string errors;
    CHECK(Json::parseFromStream(Json::CharReaderBuilder(), payload, &sent, &errors) && sent == original && detached());
    CHECK(sdk.get_oa_report_settings("u/ &") == 0 && captured.method == "GET" && captured.url == byUser);
    CHECK(captured.payload.empty() && sdk.get_json_resp()["created_at"].asInt64() == 5000000000LL && detached());
    response = R"({"message":"removed","extra":null})";
    CHECK(sdk.delete_oa_report_settings("u/ &") == 0 && captured.method == "DELETE" && captured.url == byUser);
    CHECK(captured.payload.empty() && sdk.get_json_resp().isMember("extra") && detached());
    response = "{}";
    CHECK(sdk.create_oa_report_settings(Json::Value(Json::objectValue)) == 0);
    CHECK(sdk.get_oa_report_settings("u") == 0 && sdk.delete_oa_report_settings("u") == 0);
    const auto before = transfers;
    CHECK(sdk.delete_oa_report_settings("") == CRoute4Me::ERR_PARAM && sdk.get_oa_report_settings("") == CRoute4Me::ERR_PARAM);
    body["settings"] = 1;
    CHECK(sdk.create_oa_report_settings(body) == CRoute4Me::ERR_PARAM && transfers == before);
    response = "[]";
    CHECK(sdk.create_oa_report_settings(original) == CRoute4Me::ERR_JSON);
    response = R"({"message":false})";
    CHECK(sdk.delete_oa_report_settings("u") == CRoute4Me::ERR_JSON);
    status = 403;
    CHECK(sdk.get_oa_report_settings("u") == CRoute4Me::ERR_HTTP && detached());
    status = 200;
    response = R"({"settings":{}})";
    return sdk.get_oa_report_settings("u") == 0 && detached();
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = check(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
