#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)
using Operation = int (CRoute4Me::*)(const Json::Value&);
const Operation operations[] = {&CRoute4Me::assign_vehicle_v5, &CRoute4Me::execute_vehicle_order_v5};

bool matches(const char* action, const Json::Value& body)
{
    CHECK(captured.method == "POST");
    CHECK(captured.url == std::string("https://wh.route4me.com/modules/api/v5.0/vehicles/") + action + "?api_key=key%26value");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value decoded;
    std::string errors;
    std::istringstream input(captured.payload);
    CHECK(Json::parseFromStream(reader, input, &decoded, &errors) && decoded == body);
    return true;
}

bool requests(CRoute4Me& sdk)
{
    Json::Value data(Json::objectValue);
    data["vehicle_id"] = "vehicle /&+? caf\xc3\xa9";
    data["assigned_member_id"] = Json::Int64(5000000000LL);
    data["expires_at"] = Json::Int64(5000000001LL);
    data["force-assignment"] = false;
    data["api_key"] = "body-only";
    data["extension"]["empty"] = "";
    data["extension"]["null"] = Json::Value();
    data["extension"]["ids"].append(Json::UInt64(18446744073709551615ULL));
    data["extension"]["ids"].append(Json::UInt64(18446744073709551615ULL));
    auto original = data;
    response = "[{\"vehicle_id\":\"assigned\",\"assigned_member_id\":5000000000,\"extra\":null}]";
    auto before = transfers;
    CHECK(sdk.assign_vehicle_v5(data) == 0 && transfers == before + 1 && data == original);
    CHECK(matches("assign", original) && sdk.get_raw_resp() == response);
    CHECK(sdk.get_json_resp().isArray() && sdk.get_json_resp()[0]["assigned_member_id"].asInt64() == 5000000000LL);
    CHECK(sdk.get_json_resp()[0].isMember("extra"));

    // The official cURL fixture sends these two fields as strings; do not coerce them.
    data["assigned_member_id"] = "1";
    data["expires_at"] = "1893456000";
    data.removeMember("vehicle_id");
    data["vehicle_license_plate"] = "PLATE /&+\xc3\xa9";
    data["force-assignment"] = true;
    original = data;
    response = "[]";
    CHECK(sdk.assign_vehicle_v5(data) == 0 && data == original && matches("assign", original));
    CHECK(sdk.get_json_resp().isArray() && sdk.get_json_resp().empty());

    data = Json::Value(Json::objectValue);
    data["vehicle_id"] = "vehicle /&+? caf\xc3\xa9";
    data["lat"] = -33.865;
    data["lng"] = 151.209;
    data["extension"]["id"] = Json::UInt64(18446744073709551615ULL);
    data["extension"]["null"] = Json::Value();
    original = data;
    response = "{\"vehicle_id\":\"assigned\",\"order_id\":5000000001,\"extra\":{\"flag\":false}}";
    before = transfers;
    CHECK(sdk.execute_vehicle_order_v5(data) == 0 && transfers == before + 1 && data == original);
    CHECK(matches("execute", original) && sdk.get_raw_resp() == response);
    CHECK(sdk.get_json_resp()["order_id"].asInt64() == 5000000001LL && sdk.get_json_resp()["extra"]["flag"] == false);
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (auto operation : operations) {
        for (const auto& invalid : {Json::Value(), Json::Value("text"), Json::Value(1), Json::Value(true), Json::Value(Json::arrayValue)})
            CHECK((sdk.*operation)(invalid) == CRoute4Me::ERR_SYNTAX);
        CRoute4Me badKey("escape-failure");
        CHECK((badKey.*operation)(Json::Value(Json::objectValue)) == CRoute4Me::ERR_CURL);
    }
    CHECK(transfers == before && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    const Json::Value data(Json::objectValue);
    for (auto operation : operations) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{404, "{}", CRoute4Me::ERR_HTTP},
                Failure{406, "{}", CRoute4Me::ERR_HTTP}, Failure{503, "{}", CRoute4Me::ERR_HTTP},
                Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "not JSON", CRoute4Me::ERR_JSON},
                Failure{200, "{} trailing", CRoute4Me::ERR_JSON}, Failure{200, "{\"order_id\":1,\"order_id\":2}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = "{\"stale\":true}";
            CHECK((sdk.*operation)(data) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK((sdk.*operation)(data) == failure.error && transfers == before + 1);
            CHECK(!sdk.get_json_resp().isMember("stale") && sdk.get_raw_resp() == response && detached());
        }
        status = 200; response = "{}";
        transferResult = CURLE_RECV_ERROR;
        CHECK((sdk.*operation)(data) == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK((sdk.*operation)(data) == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        CHECK((sdk.*operation)(data) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK((sdk.*operation)(data) == 0);
    }
    Json::Value ids(Json::arrayValue);
    ids.append("one");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = "[]";
    CHECK(sdk.assign_vehicle_v5(data) == 0 && matches("assign", data) && sdk.get_json_resp().isArray());
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_vehicles(2, 10) == 0 && sdk.get_json_resp()["legacy"] == true);
    CHECK(captured.url == "https://www.route4me.com/api/vehicles/view_vehicles.php?api_key=key%26value&limit=10&offset=2");
    CHECK(captured.method == "GET" && captured.payload.empty() && captured.headers.empty() && detached());
    responseHeaders.clear(); status = 200; response = "{\"order_id\":1}";
    return sdk.execute_vehicle_order_v5(data) == 0 && matches("execute", data);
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
