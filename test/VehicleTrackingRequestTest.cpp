#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/vehicles";

bool jsonHeaders()
{
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    return true;
}

bool requests(CRoute4Me& sdk)
{
    response = "{\"data\":[{\"lat\":\"-33.865\",\"lng\":\"151.209\",\"timestamp\":5000000000,\"extra\":null}]}";
    CHECK(sdk.get_vehicle_track_v5("vehicle /&+? caf\xc3\xa9") == 0);
    CHECK(captured.url == base + "/vehicle%20%2F%26%2B%3F%20caf%C3%A9/track?api_key=key%26value");
    CHECK(captured.method == "GET" && captured.payload.empty() && jsonHeaders());
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["data"][0]["timestamp"].asInt64() == 5000000000LL);
    CHECK(sdk.get_json_resp()["data"][0]["extra"].isNull());
    Json::Value options(Json::objectValue);
    options["api_key"] = Json::Value(Json::objectValue);
    options["start"] = "2026-01-01T00:00:00+02:00";
    options["end"] = "2026-01-02 /&?";
    options["extension"] = Json::UInt64(18446744073709551615ULL);
    options["flag"] = false;
    options["empty"] = "";
    const auto originalOptions = options;
    response = "{\"data\":[]}";
    CHECK(sdk.get_vehicle_track_v5("..", options) == 0 && options == originalOptions);
    CHECK(captured.url == base + "/%2E%2E/track?api_key=key%26value&end=2026-01-02%20%2F%26%3F&extension=18446744073709551615&flag=0&start=2026-01-01T00%3A00%3A00%2B02%3A00");
    CHECK(sdk.get_json_resp()["data"].isArray() && sdk.get_json_resp()["data"].empty());
    CHECK(sdk.get_vehicle_track_v5(".") == 0 && captured.url == base + "/%2E/track?api_key=key%26value");
    Json::Value numeric(Json::objectValue);
    numeric["large"] = 1e31;
    const auto originalNumeric = numeric;
    CHECK(sdk.get_vehicle_track_v5("id", numeric) == 0 && numeric == originalNumeric);
    CHECK(captured.url.find("&large=") != std::string::npos && captured.url.find("%2B") != std::string::npos);
    CHECK(captured.url.find('+') == std::string::npos);

    Json::Value data(Json::objectValue);
    data["vehicle_ids"].append("one /&+?\xc3\xa9");
    data["vehicle_ids"].append("one /&+?\xc3\xa9");
    data["lat"] = -33.865;
    data["lng"] = 151.209;
    data["extension"]["id"] = Json::UInt64(18446744073709551615ULL);
    data["extension"]["null"] = Json::Value();
    data["api_key"] = "body-only";
    const auto originalData = data;
    response = "[{\"vehicle_id\":\"one\",\"member_id\":5000000000,\"extra\":false}]";
    const auto before = transfers;
    CHECK(sdk.search_vehicles_v5(data) == 0 && data == originalData && transfers == before + 1);
    CHECK(captured.url == base + "/search?api_key=key%26value" && captured.method == "POST" && jsonHeaders());
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value decoded;
    std::string errors;
    std::istringstream input(captured.payload);
    CHECK(Json::parseFromStream(reader, input, &decoded, &errors) && decoded == data);
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()[0]["member_id"].asInt64() == 5000000000LL);
    response = "[]";
    CHECK(sdk.search_vehicles_v5(data) == 0 && sdk.get_json_resp().isArray() && sdk.get_json_resp().empty());
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (const auto& invalid : {Json::Value(), Json::Value("text"), Json::Value(1), Json::Value(true), Json::Value(Json::arrayValue)}) {
        CHECK(sdk.get_vehicle_track_v5("id", invalid) == CRoute4Me::ERR_SYNTAX);
        CHECK(sdk.search_vehicles_v5(invalid) == CRoute4Me::ERR_SYNTAX);
    }
    CHECK(sdk.get_vehicle_track_v5(nullptr) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_vehicle_track_v5("") == CRoute4Me::ERR_PARAM);
    for (const char* name : {"start", "end"}) {
        Json::Value options(Json::objectValue);
        options[name] = 123;
        CHECK(sdk.get_vehicle_track_v5("id", options) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const auto& invalid : {Json::Value(), Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
        Json::Value options(Json::objectValue);
        options["extension"] = invalid;
        CHECK(sdk.get_vehicle_track_v5("id", options) == CRoute4Me::ERR_PARAM_TP);
    }
    CHECK(sdk.get_vehicle_track_v5("escape-failure") == CRoute4Me::ERR_CURL);
    Json::Value options(Json::objectValue);
    options["start"] = "escape-failure";
    CHECK(sdk.get_vehicle_track_v5("id", options) == CRoute4Me::ERR_CURL);
    CRoute4Me badKey("escape-failure");
    CHECK(badKey.get_vehicle_track_v5("id") == CRoute4Me::ERR_CURL);
    CHECK(badKey.search_vehicles_v5(Json::Value(Json::objectValue)) == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    const Json::Value data(Json::objectValue);
    for (bool track : {true, false}) {
        auto call = [&]() { return track ? sdk.get_vehicle_track_v5("id") : sdk.search_vehicles_v5(data); };
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{404, "{}", CRoute4Me::ERR_HTTP},
                Failure{406, "{}", CRoute4Me::ERR_HTTP}, Failure{503, "{}", CRoute4Me::ERR_HTTP},
                Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "not JSON", CRoute4Me::ERR_JSON},
                Failure{200, "{} trailing", CRoute4Me::ERR_JSON}, Failure{200, "{\"data\":[],\"data\":{}}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = "{\"stale\":true}";
            CHECK(call() == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call() == failure.error && transfers == before + 1);
            CHECK(!sdk.get_json_resp().isMember("stale") && sdk.get_raw_resp() == response && detached());
        }
        status = 200; response = "{}";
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
        CHECK(call() == 0 && jsonHeaders());
    }
    Json::Value ids(Json::arrayValue);
    ids.append("one");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = "{\"data\":[]}";
    CHECK(sdk.get_vehicle_track_v5("id") == 0 && jsonHeaders() && !sdk.get_json_resp().isMember("jobId"));
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_vehicles(2, 10) == 0 && sdk.get_json_resp()["legacy"] == true);
    CHECK(captured.url == "https://www.route4me.com/api/vehicles/view_vehicles.php?api_key=key%26value&limit=10&offset=2");
    CHECK(captured.method == "GET" && captured.payload.empty() && captured.headers.empty() && detached());
    responseHeaders.clear(); status = 200; response = "[]";
    return sdk.search_vehicles_v5(data) == 0 && jsonHeaders() && sdk.get_json_resp().isArray();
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
