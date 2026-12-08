#include "SimulatedCurl.h"

#include <iostream>
#include <memory>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
using Fields = std::vector<std::pair<std::string, std::string>>;
Fields fields;
std::string fieldName;
curl_mimepart* namedPart = nullptr;
bool failMimeInit = false, failMimeData = false, freedAttached = false;
unsigned freedForms = 0;
const std::string base = "https://api.route4me.com/actions/route/";

#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)

bool matches(const char* operation, const Fields& expected, const std::string& query = "")
{
    CHECK(captured.method == "POST");
    CHECK(captured.url == base + operation + ".php?api_key=key%26value" + query);
    CHECK(captured.payload.empty() && usedMime && detached() && !freedAttached);
    CHECK(captured.headers == std::vector<std::string>{"Accept: application/json"});
    CHECK(fields == expected);
    return true;
}

bool depotUpdates(CRoute4Me& sdk)
{
    const std::string base = "https://apps.route4me.com/depots/api/v0.1/";
    Json::Value update(Json::objectValue);
    update["name"] = std::string("Main\0Depot", 10);
    update["recurring_fee"] = "0.00";
    const auto original = update;
    response = std::string("saved\0", 6);
    CHECK(sdk.update_simulation_depot("a /", update) == 0 && update == original);
    CHECK(captured.method == "PUT" && captured.url == base + "depot/a%20%2F" && captured.headers.empty());
    CHECK(fields == (Fields{{"api_key","key&value"},{"name",update["name"].asString()},{"recurring_fee","0.00"}}));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp().isNull() && usedMime && !usedVerbose && detached());
    update = Json::Value(Json::objectValue);
    update["fuel_cost_per_gallon"] = "1.20";
    update["miles_per_gallon"] = "";
    CHECK(sdk.update_depot_simulation_job("..", update) == 0 && captured.url == base + "job/%2E%2E");
    CHECK(fields == (Fields{{"api_key","key&value"},{"fuel_cost_per_gallon","1.20"},{"miles_per_gallon",""}}));
    const auto before = transfers;
    CHECK(sdk.update_simulation_depot("d", update) == CRoute4Me::ERR_PARAM);
    update["miles_per_gallon"] = 25;
    CHECK(sdk.update_depot_simulation_job("j", update) == CRoute4Me::ERR_PARAM_TP && transfers == before);
    status = 500;
    CHECK(sdk.update_simulation_depot("d", original) == CRoute4Me::ERR_HTTP && detached());
    status = 200;
    response = R"({"settings":{"name":"from previous response"}})";
    CHECK(sdk.get_vehicles(0, 10) == 0 && !usedMime && detached());
    response.clear();
    CHECK(sdk.update_simulation_depot("d", sdk.get_json_resp()["settings"]) == 0);
    return fields == (Fields{{"api_key","key&value"},{"name","from previous response"}}) &&
           sdk.get_raw_resp().empty() && !freedAttached;
}

Json::Value ids()
{
    Json::Value result(Json::arrayValue);
    result.append(Json::UInt64(18446744073709551615ULL));
    result.append("000123");
    result.append(Json::Int64(5000000000LL));
    result.append("000123");
    return result;
}

bool requests(CRoute4Me& sdk)
{
    response = "{\"success\":true,\"extension\":null}";
    auto before = transfers, freed = freedForms;
    CHECK(sdk.move_route_destination("route /&+? caf\xc3\xa9", "5000000000") == 0);
    CHECK(transfers == before + 1 && freedForms == freed + 1);
    CHECK(matches("move_route_destination", {{"to_route_id", "route /&+? caf\xc3\xa9"}, {"route_destination_id", "5000000000"}}));
    CHECK(sdk.get_json_resp()["success"] == true && sdk.get_raw_resp() == response);
    CHECK(sdk.move_route_destination("route", "18446744073709551615", "0") == 0);
    CHECK(matches("move_route_destination", {{"to_route_id", "route"}, {"route_destination_id", "18446744073709551615"}, {"after_destination_id", "0"}}));
    const auto values = ids(), original = values;
    response = "{\"deleted\":true}";
    before = transfers;
    CHECK(sdk.delete_route_destinations(values) == 0 && values == original && transfers == before + 1);
    CHECK(matches("delete_route_destination", {{"route_destination_ids", "18446744073709551615,000123,5000000000,000123"}}, "&format=json"));
    CHECK(sdk.get_json_resp()["deleted"] == true);
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers, freed = freedForms;
    for (const char* bad : {static_cast<const char*>(nullptr), ""}) {
        CHECK(sdk.move_route_destination(bad, "1") == CRoute4Me::ERR_PARAM);
        CHECK(sdk.move_route_destination("r", bad) == CRoute4Me::ERR_PARAM);
    }
    CHECK(sdk.move_route_destination("r", "1", "") == CRoute4Me::ERR_PARAM);
    for (const auto& bad : {Json::Value(), Json::Value("1"), Json::Value(1), Json::Value(Json::objectValue)})
        CHECK(sdk.delete_route_destinations(bad) == CRoute4Me::ERR_PARAM_TP);
    CHECK(sdk.delete_route_destinations(Json::Value(Json::arrayValue)) == CRoute4Me::ERR_PARAM);
    for (const auto& bad : {Json::Value(), Json::Value(0), Json::Value(-1), Json::Value(1.5), Json::Value(1.0),
            Json::Value(true), Json::Value(""), Json::Value("000"), Json::Value("1,2"), Json::Value("1&2"),
            Json::Value(std::string("12\0", 3)), Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
        auto values = ids();
        values.append(bad);
        const auto original = values;
        CHECK(sdk.delete_route_destinations(values) == CRoute4Me::ERR_PARAM && values == original);
    }
    CHECK(transfers == before && freedForms == freed && detached());
    return true;
}

bool errorsAndRecovery(CRoute4Me& sdk)
{
    struct Failure { long http; const char* body; int error; };
    for (bool remove : {false, true}) {
        auto call = [&] { return remove ? sdk.delete_route_destinations(ids()) : sdk.move_route_destination("r", "1", "2"); };
        for (const auto& failure : {Failure{403, "{}", CRoute4Me::ERR_HTTP}, Failure{503, "{\"success\":true}", CRoute4Me::ERR_HTTP},
                Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"success\":false,\"success\":true}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = "{\"stale\":true}";
            CHECK(call() == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers, freed = freedForms;
            CHECK(call() == failure.error && transfers == before + 1 && freedForms == freed + 1);
            CHECK(!sdk.get_json_resp().isMember("stale") && sdk.get_raw_resp() == response && detached() && !freedAttached);
        }
        status = 200; response = "{\"success\":true}";
        transferResult = CURLE_RECV_ERROR;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false;
        failSetopt = true;
        auto before = transfers, freed = freedForms;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && transfers == before && freedForms == freed + 1 && detached());
        failSetopt = false;
        CHECK(call() == 0);
        failMimeInit = true;
        before = transfers;
        CHECK(call() == CRoute4Me::ERR_CURL && transfers == before && sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
        failMimeInit = false;
        CHECK(call() == 0);
        failMimeData = true;
        before = transfers; freed = freedForms;
        CHECK(call() == CRoute4Me::ERR_CURL && transfers == before && freedForms == freed + 1 && sdk.get_json_resp().isNull());
        failMimeData = false;
        CHECK(call() == 0 && detached() && !freedAttached);
    }
    CRoute4Me badKey("escape-failure");
    const auto before = transfers, freed = freedForms;
    CHECK(badKey.move_route_destination("r", "1") == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && freedForms == freed + 1 && detached() && !freedAttached);
    // Existing form and JSON requests retain their original headers and behavior.
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.share_routes("r", "nobody@example.invalid") == 0);
    CHECK(usedMime && captured.headers.empty() && fields == (Fields{{"recipient_email", "nobody@example.invalid"}}));
    CHECK(sdk.get_vehicles(0, 10) == 0 && !usedMime && captured.headers.empty() && captured.payload.empty() && detached());
    status = 200; response = "{}";
    const Json::Value object(Json::objectValue);
    CHECK(sdk.create_vehicle_capacity_profile(object) == 0 && !usedMime &&
          captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    return sdk.move_route_destination("r", "1") == 0 && detached() && !freedAttached;
}

bool clientDestructionOrder(bool destroyOlderFirst)
{
    auto older = std::make_unique<CRoute4Me>("older");
    auto newer = std::make_unique<CRoute4Me>("newer");
    const std::string olderReply = R"({"client":"older"})";
    const std::string newerReply = R"({"client":"newer"})";
    const auto before = transfers, freed = freedForms;

    response = olderReply;
    CHECK(older->move_route_destination("r", "1") == 0 && detached());
    response = newerReply;
    CHECK(newer->move_route_destination("r", "2") == 0 && detached());
    CHECK(older->get_raw_resp() == olderReply && older->get_json_resp()["client"] == "older");
    CHECK(newer->get_raw_resp() == newerReply && newer->get_json_resp()["client"] == "newer");

    auto& departing = destroyOlderFirst ? older : newer;
    CRoute4Me& survivor = destroyOlderFirst ? *newer : *older;
    const char* survivorKey = destroyOlderFirst ? "newer" : "older";
    response = "{";
    CHECK(departing->move_route_destination("r", "3") == CRoute4Me::ERR_JSON);
    CHECK(departing->get_raw_resp() == response && departing->get_json_resp().isNull() && detached());
    departing.reset();

    CHECK(survivor.get_raw_resp() == (destroyOlderFirst ? newerReply : olderReply));
    CHECK(survivor.get_json_resp()["client"] == survivorKey);
    response = R"({"reused":true})";
    CHECK(survivor.move_route_destination("r", "4") == 0);
    CHECK(captured.url == base + "move_route_destination.php?api_key=" + survivorKey);
    CHECK(survivor.get_raw_resp() == response && survivor.get_json_resp()["reused"] == true);
    CHECK(transfers == before + 4 && freedForms == freed + 4 && detached() && !freedAttached);
    return true;
}
}

extern "C" curl_mime* __real_curl_mime_init(CURL*);
extern "C" curl_mime* __wrap_curl_mime_init(CURL* handle)
{
    fields.clear(); namedPart = nullptr; fieldName.clear();
    return failMimeInit ? nullptr : __real_curl_mime_init(handle);
}
extern "C" CURLcode __real_curl_mime_name(curl_mimepart*, const char*);
extern "C" CURLcode __wrap_curl_mime_name(curl_mimepart* part, const char* name)
{
    namedPart = part; fieldName = name;
    return __real_curl_mime_name(part, name);
}
extern "C" CURLcode __real_curl_mime_data(curl_mimepart*, const char*, size_t);
extern "C" CURLcode __wrap_curl_mime_data(curl_mimepart* part, const char* value, size_t size)
{
    if (failMimeData) return CURLE_OUT_OF_MEMORY;
    if (part != namedPart || !value) return CURLE_BAD_FUNCTION_ARGUMENT;
    fields.emplace_back(fieldName, size == CURL_ZERO_TERMINATED ? std::string(value) : std::string(value, size));
    return __real_curl_mime_data(part, value, size);
}
extern "C" void __real_curl_mime_free(curl_mime* form);
extern "C" void __wrap_curl_mime_free(curl_mime* form)
{
    if (form) {
        ++freedForms;
        if (form == simulated_curl::attachedMime) freedAttached = true;
    }
    __real_curl_mime_free(form);
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        CRoute4Me verboseSdk("key&value", true);
        passed = requests(sdk) && validation(sdk) && errorsAndRecovery(sdk) && depotUpdates(verboseSdk);
    }
    passed = passed && clientDestructionOrder(true) && clientDestructionOrder(false);
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
