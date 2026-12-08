#include "SimulatedCurl.h"

#include <iostream>
#include <map>
#include <route4me.h>

namespace {
using namespace simulated_curl;
using Parts = std::multimap<std::string, std::string>;
Parts textParts, fileParts;
curl_mimepart* namedPart = nullptr;
std::string partName;
bool freedWhileAttached = false;
unsigned freedForms = 0;

const std::string depots = "offline input/depots.csv";
const std::string locations = "offline input/locations.csv";
const std::string receipt = R"({"result":{"job":"offline-job","fields":{"name":"from-response"}},"extra":null})";

#define CHECK(expr) do { if (!(expr)) { std::cerr << "Depot simulation check failed at line " << __LINE__ << '\n'; return false; } } while (false)

class Client : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    const std::string& raw() const { return m_raw_resp; }
};

bool matches(const Json::Value& fields, const std::string& depotsPath, const std::string& locationsPath)
{
    Parts expected{{"simulation.api_key", "fixture&key"}};
    for (auto it = fields.begin(); it != fields.end(); ++it)
        expected.emplace("simulation." + it.name(), it->asString());
    CHECK(captured.method == "POST" && captured.url == "https://apps.route4me.com/depots/api/v0.1/optimization/");
    CHECK(captured.payload.empty() && usedMime && !usedVerbose && !usedHeaderCallback);
    CHECK(captured.headers == std::vector<std::string>{"Accept: application/json"});
    CHECK(textParts == expected);
    CHECK(fileParts == (Parts{{"simulation.depots", depotsPath}, {"simulation.locations", locationsPath}}));
    CHECK(detached() && !freedWhileAttached);
    return true;
}

bool territoryCreation(Client& sdk)
{
    const std::string vendors = "nørth & + / vendor";
    const std::string stores("s\0t", 3);
    const std::string empty;
    const std::string finalHeaders = "HTTP/1.1 201 Created\r\nX-Depot: 01\r\nX-Depot: 02\r\n\r\n";
    status = 201;
    response = std::string("opaque\0body", 11);
    responseHeaders = "HTTP/1.1 100 Continue\r\nX-Interim: 1\r\n\r\n" + finalHeaders;
    const auto start = transfers;
    CHECK(sdk.create_depot_territory(vendors) == 0);
    CHECK(captured.method == "POST" && captured.payload.empty() && captured.headers.empty());
    CHECK(captured.url == "https://route4me.com/depot.php/territory/api/v1.0/territory/?api_key=fixture%26key");
    CHECK(textParts == (Parts{{"vendors", vendors}}) && fileParts.empty() && usedMime && !usedVerbose);
    CHECK(usedHeaderCallback && detached() && !freedWhileAttached);
    CHECK(sdk.raw() == response && sdk.get_json_resp()["status"].asInt() == 201);
    CHECK(sdk.get_json_resp()["headers"].asString() == finalHeaders);
    CHECK(sdk.create_depot_territory(sdk.raw(), &stores) == 0);
    CHECK(textParts == (Parts{{"vendors", response}, {"stores", stores}}));
    status = 204; response.clear(); responseHeaders.clear();
    CHECK(sdk.create_depot_territory(vendors, &empty) == 0);
    CHECK(textParts == (Parts{{"vendors", vendors}, {"stores", ""}}));
    CHECK(sdk.raw().empty() && sdk.get_json_resp()["status"].asInt() == 204);
    CHECK(sdk.get_json_resp()["headers"].asString().empty() && transfers == start + 3);

    for (long failure : {302L, 422L, 503L}) {
        status = failure; response = "service reply";
        const auto before = transfers;
        CHECK(sdk.create_depot_territory(vendors) == CRoute4Me::ERR_HTTP && transfers == before + 1);
        CHECK(sdk.get_json_resp()["status"].asInt() == failure && sdk.raw() == response && detached());
    }
    Client emptyKey("");
    const auto before = transfers;
    CHECK(emptyKey.create_depot_territory(vendors) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.create_depot_territory(" \t\n") == CRoute4Me::ERR_PARAM && transfers == before);
    CHECK(sdk.raw().empty() && sdk.get_json_resp().isNull());
    transferResult = CURLE_RECV_ERROR;
    CHECK(sdk.create_depot_territory(vendors) == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull());
    transferResult = CURLE_OK; status = 200; response = "raw read";
    CHECK(sdk.get_depot_territory(1) == 0 && !usedMime && !usedHeaderCallback);
    CHECK(sdk.raw() == response && sdk.get_json_resp().isNull() && detached());
    return true;
}

bool requests(Client& sdk)
{
    Json::Value fields(Json::objectValue);
    for (const char* name : {"miles", "cost_per_vehicle_per_hour", "cost_per_driver_per_hour",
            "labor_peak_season", "hours", "drivers", "avg_time", "peak_season_start", "peak_season_stop",
            "departure_day", "departure_time"})
        fields[name] = "01";
    fields["fuel"] = "01.20";
    fields["work_days"] = "";
    fields["name"] = std::string("a\0b", 3);
    fields["vehicle_cost_per_time_period"] = "unit /&+\n";
    const Json::Value original(fields);

    response = receipt; status = 201;
    const auto before = transfers, freed = freedForms;
    CHECK(sdk.create_depot_simulation(depots, locations, fields) == 0);
    CHECK(fields == original && matches(original, depots, locations));
    CHECK(sdk.raw() == receipt && sdk.get_json_resp()["result"]["job"] == "offline-job");
    CHECK(sdk.get_json_resp().isMember("extra"));

    // The file path and options can refer to storage from the same previous response.
    const Json::Value priorFields(sdk.get_json_resp()["result"]["fields"]);
    response = R"("received")";
    CHECK(sdk.create_depot_simulation(sdk.raw(), locations, sdk.get_json_resp()["result"]["fields"]) == 0);
    CHECK(matches(priorFields, receipt, locations));
    CHECK(sdk.raw() == response && sdk.get_json_resp() == "received");
    CHECK(transfers == before + 2 && freedForms == freed + 2);
    return true;
}

bool validation(Client& sdk)
{
    Json::Value fields(Json::objectValue);
    const auto before = transfers;
    CRoute4Me keyless("");
    CHECK(keyless.create_depot_simulation(depots, locations, fields) == CRoute4Me::ERR_PARAM);
    for (const auto& path : {std::string(), std::string("a\0b", 3)}) {
        CHECK(sdk.create_depot_simulation(path, locations, fields) == CRoute4Me::ERR_PARAM);
        CHECK(sdk.create_depot_simulation(depots, path, fields) == CRoute4Me::ERR_PARAM);
    }
    CHECK(sdk.create_depot_simulation(depots, locations, Json::Value(Json::arrayValue)) == CRoute4Me::ERR_PARAM);
    for (const char* name : {"other", "routes", "optimization_id", "api_key", "depots", "locations", "simulation.api_key"}) {
        fields[name] = "value";
        CHECK(sdk.create_depot_simulation(depots, locations, fields) == CRoute4Me::ERR_PARAM);
        fields.removeMember(name);
    }
    for (const auto& value : {Json::Value(5), Json::Value(false), Json::Value(), Json::Value(Json::arrayValue)}) {
        fields["fuel"] = value;
        CHECK(sdk.create_depot_simulation(depots, locations, fields) == CRoute4Me::ERR_PARAM_TP);
    }
    CHECK(sdk.raw().empty() && sdk.get_json_resp().isNull() && transfers == before && detached());
    return true;
}

bool failuresAndReuse(Client& sdk)
{
    const Json::Value empty(Json::objectValue);
    status = 201; response = receipt;
    CHECK(sdk.create_depot_simulation(depots, locations, empty) == 0 && sdk.raw() == receipt);
    const auto beforeFileFailure = transfers, freedBeforeFileFailure = freedForms;
    CHECK(sdk.create_depot_simulation(depots, "unreadable.csv", empty) == CRoute4Me::ERR_CURL);
    CHECK(fileParts == (Parts{{"simulation.depots", depots}}));
    CHECK(transfers == beforeFileFailure && freedForms == freedBeforeFileFailure + 1);
    CHECK(sdk.raw().empty() && sdk.get_json_resp().isNull() && detached() && !freedWhileAttached);
    CHECK(sdk.create_depot_simulation(depots, locations, empty) == 0 && matches(empty, depots, locations));
    CHECK(transfers == beforeFileFailure + 1 && sdk.get_json_resp()["result"]["job"] == "offline-job");

    struct Failure { long http; const char* body; int code; };
    for (const auto& failure : {Failure{307, "redirect", CRoute4Me::ERR_HTTP},
            Failure{422, R"({"detail":"invalid"})", CRoute4Me::ERR_HTTP},
            Failure{200, R"({"job":1,"job":2})", CRoute4Me::ERR_JSON},
            Failure{200, "{} trailing", CRoute4Me::ERR_JSON}, Failure{201, "", CRoute4Me::ERR_CURL_EMPTY},
            Failure{200, R"({"errors":["invalid"]})", CRoute4Me::ERR_API}}) {
        status = failure.http; response = failure.body;
        const auto before = transfers, freed = freedForms;
        CHECK(sdk.create_depot_simulation(depots, locations, empty) == failure.code);
        CHECK(transfers == before + 1 && freedForms == freed + 1 && matches(empty, depots, locations));
        CHECK(sdk.raw() == response);
        if (failure.code == CRoute4Me::ERR_API)
            CHECK(sdk.get_json_resp()["errors"][0] == "invalid");
        else
            CHECK(sdk.get_json_resp().isNull());
    }
    status = 200; response = receipt;
    transferResult = CURLE_RECV_ERROR;
    const auto before = transfers;
    CHECK(sdk.create_depot_simulation(depots, locations, empty) == CRoute4Me::ERR_CURL_RESP);
    CHECK(sdk.raw().empty() && sdk.get_json_resp().isNull() && matches(empty, depots, locations));
    transferResult = CURLE_OK;
    CHECK(sdk.create_depot_simulation(depots, locations, empty) == 0 && matches(empty, depots, locations));
    CHECK(transfers == before + 2 && sdk.get_json_resp()["result"]["job"] == "offline-job");
    return true;
}
}

extern "C" curl_mime* __real_curl_mime_init(CURL*);
extern "C" curl_mime* __wrap_curl_mime_init(CURL* handle)
{
    textParts.clear();
    fileParts.clear();
    namedPart = nullptr;
    return __real_curl_mime_init(handle);
}

extern "C" CURLcode __real_curl_mime_name(curl_mimepart*, const char*);
extern "C" CURLcode __wrap_curl_mime_name(curl_mimepart* part, const char* name)
{
    namedPart = part;
    partName = name;
    return __real_curl_mime_name(part, name);
}

extern "C" CURLcode __real_curl_mime_data(curl_mimepart*, const char*, size_t);
extern "C" CURLcode __wrap_curl_mime_data(curl_mimepart* part, const char* value, size_t size)
{
    if (part != namedPart || !value) return CURLE_BAD_FUNCTION_ARGUMENT;
    textParts.emplace(partName, size == CURL_ZERO_TERMINATED ? std::string(value) : std::string(value, size));
    return __real_curl_mime_data(part, value, size);
}

extern "C" CURLcode __wrap_curl_mime_filedata(curl_mimepart* part, const char* path)
{
    if (part != namedPart || !path) return CURLE_BAD_FUNCTION_ARGUMENT;
    if (std::string(path) == "unreadable.csv") return CURLE_READ_ERROR;
    fileParts.emplace(partName, path);
    return CURLE_OK;
}

extern "C" void __real_curl_mime_free(curl_mime*);
extern "C" void __wrap_curl_mime_free(curl_mime* form)
{
    if (form) {
        ++freedForms;
        if (form == simulated_curl::attachedMime) freedWhileAttached = true;
    }
    __real_curl_mime_free(form);
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        Client sdk("fixture&key", true);
        passed = territoryCreation(sdk) && requests(sdk) && validation(sdk) && failuresAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
