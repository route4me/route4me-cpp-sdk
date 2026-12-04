#include "SimulatedCurl.h"
#include <iostream>
#include <limits>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)

Json::Value payload(const char* type = "certain_number_of_total_elapsed_time")
{
    Json::Value data(Json::objectValue), entry(Json::objectValue);
    data["route_id"].append("route / &+? caf\xc3\xa9");
    data["route_id"].append("route / &+? caf\xc3\xa9");
    entry["type"] = type;
    entry["duration"] = 900;
    entry["params"].append(3600);
    entry["params"].append(7200);
    data["breaks"].append(entry);
    data["replace_existing_breaks"] = false;
    return data;
}

bool matches(const Json::Value& expected)
{
    CHECK(captured.method == "POST");
    CHECK(captured.url == "https://wh.route4me.com/modules/api/v5.0/route-breaks?api_key=key%26value");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value decoded;
    std::string errors;
    std::istringstream input(captured.payload);
    CHECK(Json::parseFromStream(reader, input, &decoded, &errors) && decoded == expected);
    return true;
}

bool requests(CRoute4Me& sdk)
{
    for (const char* type : {"certain_number_of_total_elapsed_time", "certain_number_of_locations",
            "certain_number_of_service_time", "certain_number_of_travel_time", "approximate_time_of_day"}) {
        auto data = payload(type);
        data["extension"]["null"] = Json::Value();
        data["extension"]["text"] = std::string("a\0b", 3);
        data["extension"]["wide"] = std::numeric_limits<Json::UInt64>::max();
        data["api_key"] = "body-only";
        const auto original = data;
        response = "{\"status\":true,\"status_code\":200,\"is_success_status_code\":true,\"extension\":null}";
        const auto before = transfers;
        CHECK(sdk.insert_route_breaks(data) == 0 && transfers == before + 1 && data == original && matches(original));
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["status"] == true);
        CHECK(sdk.get_json_resp()["status_code"] == 200 && sdk.get_json_resp().isMember("extension"));
    }
    auto data = payload();
    data["replace_existing_breaks"] = true;
    data["breaks"][0]["duration"] = std::numeric_limits<Json::UInt64>::max();
    data["breaks"][0]["params"][0] = Json::Int64(5000000000LL);
    data["breaks"].append(payload("certain_number_of_locations")["breaks"][0]);
    const auto original = data;
    CHECK(sdk.insert_route_breaks(data) == 0 && data == original && matches(original));
    response = "{\"status\":false,\"message\":\"not inserted\"}";
    CHECK(sdk.insert_route_breaks(data) == CRoute4Me::ERR_API && sdk.get_raw_resp() == response);
    CHECK(sdk.get_json_resp()["message"] == "not inserted");
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"), Json::Value(Json::arrayValue)})
        CHECK(sdk.insert_route_breaks(bad) == CRoute4Me::ERR_PARAM_TP);
    for (const char* name : {"route_id", "breaks", "replace_existing_breaks"}) {
        auto data = payload();
        data.removeMember(name);
        CHECK(sdk.insert_route_breaks(data) == CRoute4Me::ERR_PARAM_TP);
        data[name] = Json::Value();
        CHECK(sdk.insert_route_breaks(data) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
        auto data = payload(); data["route_id"][0] = bad;
        CHECK(sdk.insert_route_breaks(data) == CRoute4Me::ERR_PARAM_TP);
        data = payload(); data["breaks"][0]["type"] = bad;
        CHECK(sdk.insert_route_breaks(data) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const auto& bad : {Json::Value(), Json::Value(1.0), Json::Value(1.5), Json::Value(true), Json::Value("1"), Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
        auto data = payload(); data["breaks"][0]["duration"] = bad;
        CHECK(sdk.insert_route_breaks(data) == CRoute4Me::ERR_PARAM_TP);
        data = payload(); data["breaks"][0]["params"][0] = bad;
        CHECK(sdk.insert_route_breaks(data) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const char* name : {"type", "duration", "params"}) {
        auto data = payload(); data["breaks"][0].removeMember(name);
        CHECK(sdk.insert_route_breaks(data) == CRoute4Me::ERR_PARAM_TP);
    }
    auto data = payload(); data["breaks"][0] = 1;
    CHECK(sdk.insert_route_breaks(data) == CRoute4Me::ERR_PARAM_TP);
    data = payload(); data["breaks"][0]["params"] = 1;
    CHECK(sdk.insert_route_breaks(data) == CRoute4Me::ERR_PARAM_TP);
    data = payload(); data["replace_existing_breaks"] = 0;
    CHECK(sdk.insert_route_breaks(data) == CRoute4Me::ERR_PARAM_TP);
    CRoute4Me badKey("escape-failure");
    CHECK(badKey.insert_route_breaks(payload()) == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    const auto data = payload();
    struct Failure { long http; const char* body; int error; };
    for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{404, "{\"status\":false}", CRoute4Me::ERR_HTTP},
            Failure{406, "{\"status\":false}", CRoute4Me::ERR_HTTP}, Failure{503, "{\"status\":true}", CRoute4Me::ERR_HTTP},
            Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
            Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "not JSON", CRoute4Me::ERR_JSON},
            Failure{200, "{} trailing", CRoute4Me::ERR_JSON}, Failure{200, "{\"status\":true,\"status\":false}", CRoute4Me::ERR_JSON},
            Failure{200, "1", CRoute4Me::ERR_JSON}, Failure{200, "[]", CRoute4Me::ERR_JSON}, Failure{200, "{}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"status\":null}", CRoute4Me::ERR_JSON}, Failure{200, "{\"status\":1}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"status\":\"true\"}", CRoute4Me::ERR_JSON}, Failure{200, "{\"status\":false}", CRoute4Me::ERR_API},
            Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
        status = 200; response = "{\"status\":true,\"stale\":true}";
        CHECK(sdk.insert_route_breaks(data) == 0);
        status = failure.http; response = failure.body;
        const auto before = transfers;
        CHECK(sdk.insert_route_breaks(data) == failure.error && transfers == before + 1 && detached());
        CHECK((!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("stale")) && sdk.get_raw_resp() == response);
    }
    status = 200; response = "{\"status\":true}";
    transferResult = CURLE_RECV_ERROR;
    CHECK(sdk.insert_route_breaks(data) == CRoute4Me::ERR_CURL_RESP && detached());
    transferResult = CURLE_OK;
    failInfo = true;
    CHECK(sdk.insert_route_breaks(data) == CRoute4Me::ERR_CURL_RESP && detached());
    failInfo = false;
    failSetopt = true;
    const auto before = transfers;
    CHECK(sdk.insert_route_breaks(data) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
    failSetopt = false;
    CHECK(sdk.insert_route_breaks(data) == 0 && matches(data));
    Json::Value ids(Json::arrayValue); ids.append("one");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = "{\"status\":true}";
    CHECK(sdk.insert_route_breaks(data) == 0 && matches(data) && !sdk.get_json_resp().isMember("jobId"));
    CHECK(sdk.get_routes_web_v5() == 0 && captured.method == "GET" && captured.payload.empty());
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_route_q() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    responseHeaders.clear(); status = 200; response = "{\"status\":true}";
    return sdk.insert_route_breaks(data) == 0 && matches(data);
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
