#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)

bool matches(const std::string& operation, const Json::Value& body)
{
    CHECK(captured.method == "POST");
    CHECK(captured.url == "https://wh.route4me.com/modules/api/v5.0/address-book/addresses/" + operation + "?api_key=key%26value");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(usedHeaderCallback && !usedMime && detached());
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
    Json::Value ids(Json::arrayValue);
    ids.append(Json::Int64(5000000000LL));
    ids.append(Json::UInt64(18446744073709551615ULL));
    ids.append(Json::Int64(5000000000LL));
    const auto originalIds = ids;
    const char* filename = "Caf\xc3\xa9 /&+ report.csv";
    Json::Value body(Json::objectValue);
    body["ids"] = ids;
    body["filename"] = filename;
    status = 202;
    response.clear();
    responseHeaders = "HTTP/1.1 100 Continue\r\nLocation: stale\r\nX-Job-Id: stale\r\n\r\n"
                      "HTTP/1.1 202 Accepted\r\nLocation: https://files.example.invalid/export/result\r\n"
                      "X-Job-Id: job-one\r\nX-R4M-Async-Job-Running-Time: 99\r\n\r\n";
    auto before = transfers;
    CHECK(sdk.export_address_book_contacts_by_ids_v5(ids, filename) == 0 && transfers == before + 1);
    CHECK(ids == originalIds && matches("export", body));
    CHECK(sdk.get_json_resp()["status"] == 202 && sdk.get_json_resp()["data"].isNull());
    CHECK(sdk.get_json_resp()["jobId"] == "job-one");
    CHECK(sdk.get_json_resp()["location"] == "https://files.example.invalid/export/result");
    CHECK(!sdk.get_json_resp().isMember("runningTime") && sdk.get_raw_resp().empty());

    Json::Value territories(Json::arrayValue);
    territories.append("AREA /&+\xc3\xa9");
    territories.append("00123");
    territories.append(std::string("area\0id", 7));
    territories.append("00123");
    const auto originalTerritories = territories;
    body = Json::Value(Json::objectValue);
    body["territory_ids"] = territories;
    body["filename"] = filename;
    response = "{\"queued\":true,\"extra\":null}";
    responseHeaders = "HTTP/1.1 202 Accepted\r\nlocation: /status/area-job\r\nx-job-id: area-job\r\n\r\n";
    before = transfers;
    CHECK(sdk.export_address_book_contacts_by_area_ids_v5(territories, filename) == 0 && transfers == before + 1);
    CHECK(territories == originalTerritories && matches("export-by-area-ids", body));
    CHECK(sdk.get_json_resp()["data"]["queued"] == true && sdk.get_json_resp()["data"].isMember("extra"));
    CHECK(sdk.get_json_resp()["jobId"] == "area-job" && sdk.get_json_resp()["location"] == "/status/area-job");
    CHECK(sdk.get_raw_resp() == response);

    Json::Value filter(Json::objectValue);
    filter["filename"] = filename;
    filter["query"] = "Caf\xc3\xa9 /&+";
    filter["bounding_box"]["top"] = 41.5;
    filter["bounding_box"]["left"] = -75.25;
    filter["bounding_box"]["bottom"] = 40;
    filter["bounding_box"]["right"] = -74;
    Json::Value circle(Json::objectValue);
    circle["type"] = "circle";
    circle["value"]["center"]["lat"] = 40;
    circle["value"]["center"]["lng"] = -74;
    circle["value"]["distance"] = 1000;
    filter["selected_areas"].append(circle);
    filter["selected_areas"].append(circle);
    filter["extension_field"] = Json::Value();
    filter["api_key"] = "body-only";
    const auto originalFilter = filter;
    body = Json::Value(Json::objectValue);
    body["filter"] = filter;
    responseHeaders.clear();
    response.clear();
    before = transfers;
    CHECK(sdk.export_address_book_contacts_by_areas_v5(filter) == 0 && transfers == before + 1);
    CHECK(filter == originalFilter && matches("export-by-areas", body));
    CHECK(sdk.get_json_resp()["jobId"] == "" && sdk.get_json_resp()["location"] == "");
    CHECK(sdk.get_json_resp()["data"].isNull());
    // Header-only completion is accepted on each submission endpoint.
    CHECK(sdk.export_address_book_contacts_by_area_ids_v5(territories, filename) == 0);
    CHECK(sdk.get_json_resp()["data"].isNull());
    return true;
}

bool validation(CRoute4Me& sdk)
{
    Json::Value ids(Json::arrayValue), territories(Json::arrayValue), filter(Json::objectValue);
    ids.append(1);
    territories.append("area");
    const auto before = transfers;
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"), Json::Value(Json::objectValue)}) {
        CHECK(sdk.export_address_book_contacts_by_ids_v5(bad, "file.csv") == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.export_address_book_contacts_by_area_ids_v5(bad, "file.csv") == CRoute4Me::ERR_PARAM_TP);
    }
    for (const auto& bad : {Json::Value(), Json::Value(true), Json::Value("1"), Json::Value(1.0), Json::Value(Json::objectValue)}) {
        Json::Value badIds(Json::arrayValue);
        badIds.append(bad);
        CHECK(sdk.export_address_book_contacts_by_ids_v5(badIds, "file.csv") == CRoute4Me::ERR_PARAM_TP);
    }
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value(1.0), Json::Value(Json::objectValue)}) {
        Json::Value badIds(Json::arrayValue);
        badIds.append(bad);
        CHECK(sdk.export_address_book_contacts_by_area_ids_v5(badIds, "file.csv") == CRoute4Me::ERR_PARAM_TP);
    }
    Json::Value empty(Json::arrayValue);
    CHECK(sdk.export_address_book_contacts_by_ids_v5(empty, "file.csv") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.export_address_book_contacts_by_area_ids_v5(empty, "file.csv") == CRoute4Me::ERR_PARAM);
    empty.append("");
    CHECK(sdk.export_address_book_contacts_by_area_ids_v5(empty, "file.csv") == CRoute4Me::ERR_PARAM);
    for (const char* bad : {static_cast<const char*>(nullptr), ""}) {
        CHECK(sdk.export_address_book_contacts_by_ids_v5(ids, bad) == CRoute4Me::ERR_PARAM);
        CHECK(sdk.export_address_book_contacts_by_area_ids_v5(territories, bad) == CRoute4Me::ERR_PARAM);
    }
    for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"), Json::Value(Json::arrayValue)})
        CHECK(sdk.export_address_book_contacts_by_areas_v5(bad) == CRoute4Me::ERR_PARAM_TP);
    CRoute4Me badKey("escape-failure");
    CHECK(badKey.export_address_book_contacts_by_ids_v5(ids, "file.csv") == CRoute4Me::ERR_CURL);
    CHECK(badKey.export_address_book_contacts_by_area_ids_v5(territories, "file.csv") == CRoute4Me::ERR_CURL);
    CHECK(badKey.export_address_book_contacts_by_areas_v5(filter) == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    Json::Value ids(Json::arrayValue), territories(Json::arrayValue), filter(Json::objectValue);
    ids.append(1);
    territories.append("area");
    filter["filename"] = "file.csv";
    for (int operation = 0; operation < 3; ++operation) {
        auto call = [&] {
            if (operation == 0) return sdk.export_address_book_contacts_by_ids_v5(ids, "file.csv");
            if (operation == 1) return sdk.export_address_book_contacts_by_area_ids_v5(territories, "file.csv");
            return sdk.export_address_book_contacts_by_areas_v5(filter);
        };
        status = 200;
        response = "{\"old\":true}";
        responseHeaders = "HTTP/1.1 200 OK\r\nX-Job-Id: old\r\nLocation: old-location\r\n\r\n";
        CHECK(call() == 0 && sdk.get_json_resp()["data"]["old"] == true);
        for (long code : {302L, 303L, 404L, 406L, 503L}) {
            status = code;
            CHECK(call() == CRoute4Me::ERR_HTTP && sdk.get_json_resp().isNull() && detached());
            CHECK(sdk.get_raw_resp() == response);
        }
        status = 200;
        for (const char* invalid : {"not JSON", "{} trailing"}) {
            response = invalid;
            CHECK(call() == CRoute4Me::ERR_JSON && sdk.get_json_resp().isNull() && detached());
        }
        response.clear();
        for (long code : {200L, 204L}) {
            status = code;
            CHECK(call() == CRoute4Me::ERR_CURL_EMPTY && sdk.get_json_resp().isNull());
        }
        status = 202;
        response = "{\"errors\":[\"denied\"]}";
        CHECK(call() == CRoute4Me::ERR_API && sdk.get_json_resp()["errors"][0] == "denied");
        response = "{\"queued\":true}";
        transferResult = CURLE_RECV_ERROR;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull() && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull() && detached());
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        CHECK(call() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        responseHeaders.clear();
        CHECK(call() == 0 && sdk.get_json_resp()["status"] == 202 && sdk.get_json_resp()["data"]["queued"] == true);
        CHECK(sdk.get_json_resp()["jobId"] == "" && sdk.get_json_resp()["location"] == "");
    }
    // A subsequent non-job request has neither retained headers nor a job envelope.
    status = 200;
    response = "[]";
    responseHeaders = "HTTP/1.1 200 OK\r\nX-Job-Id: ignored\r\nLocation: ignored\r\n\r\n";
    CHECK(sdk.get_address_book_depots_v5() == 0 && sdk.get_json_resp().isArray());
    CHECK(!usedHeaderCallback && captured.method == "GET" && captured.payload.empty() && detached());
    // The preexisting ID lookup retains its response and error policy.
    status = 503;
    response = "{\"legacy\":true}";
    CHECK(sdk.get_address_book_contacts_by_ids_v5(ids) == 0 && sdk.get_json_resp()["legacy"] == true);
    CHECK(!usedHeaderCallback && captured.method == "POST" && detached());
    status = 202;
    response.clear();
    responseHeaders.clear();
    CHECK(sdk.export_address_book_contacts_by_ids_v5(ids, "file.csv") == 0);
    CHECK(usedHeaderCallback && sdk.get_json_resp()["data"].isNull() && sdk.get_json_resp()["jobId"] == "" && detached());
    return true;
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
