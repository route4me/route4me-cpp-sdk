#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Location export check failed at line " << __LINE__ << '\n'; return false; } } while (false)

bool matches(const Json::Value& options)
{
    CHECK(captured.method == "POST");
    CHECK(captured.url == "https://wh.route4me.com/modules/api/v5.0/address-book/locations/export?api_key=key%26value");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(usedHeaderCallback && !usedVerbose && !usedMime && detached());
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value decoded;
    std::string errors;
    std::istringstream input(captured.payload);
    CHECK(Json::parseFromStream(reader, input, &decoded, &errors) && decoded == options);
    return true;
}

bool requests(CRoute4Me& sdk)
{
    Json::Value options(Json::objectValue);
    options["filters"]["search_query"] = "Caf\xc3\xa9 &/";
    options["format"] = "csv";
    options["filename"] = "locations.csv";
    options["columns"].append("address_id");
    options["columns"].append("address_id");
    options["api_key"] = "body-only";
    options["extension"]["wide"] = Json::UInt64(18446744073709551615ULL);
    options["extension"]["opaque"] = std::string("a\0b", 3);
    options["extension"]["unset"] = Json::Value();
    const auto original = options;
    status = 202;
    response.clear();
    responseHeaders = "HTTP/1.1 100 Continue\r\nLocation: interim\r\nX-Job-Id: interim\r\n\r\n"
                      "HTTP/1.1 202 Accepted\r\nLocation: first\r\nlOcAtIoN: ../exports/result?x=%2F#part\r\n\r\n";
    auto before = transfers;
    CHECK(sdk.export_locations_v5(options) == 0 && transfers == before + 1 && options == original && matches(original));
    CHECK(sdk.get_json_resp()["status"] == 202 && sdk.get_json_resp()["data"].isNull() && sdk.get_raw_resp().empty());
    CHECK(sdk.get_json_resp()["location"] == "../exports/result?x=%2F#part" && sdk.get_json_resp()["jobId"] == "");

    status = 200;
    response = R"({"next":{"filename":"locations.csv","include":false},"unknown":[2,1,2]})";
    responseHeaders = "HTTP/1.1 200 OK\r\nx-job-id: first\r\nX-Job-Id: final\r\n"
                      "Location: https://download.example.invalid/results?q=%2B\r\n\r\n";
    const Json::Value empty(Json::objectValue);
    before = transfers;
    CHECK(sdk.export_locations_v5(empty) == 0 && transfers == before + 1 && matches(empty));
    CHECK(sdk.get_json_resp()["location"] == "https://download.example.invalid/results?q=%2B");
    CHECK(sdk.get_json_resp()["jobId"] == "final" && sdk.get_json_resp()["status"] == 200);
    CHECK(sdk.get_json_resp()["data"]["unknown"].size() == 3 && sdk.get_raw_resp() == response);

    const auto next = sdk.get_json_resp()["data"]["next"];
    status = 202;
    response.clear();
    responseHeaders.clear();
    before = transfers;
    CHECK(sdk.export_locations_v5(sdk.get_json_resp()["data"]["next"]) == 0 && transfers == before + 1 && matches(next));
    CHECK(sdk.get_json_resp()["jobId"] == "" && sdk.get_json_resp()["location"] == "");
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    const Json::Value options(Json::objectValue);
    const auto before = transfers;
    CRoute4Me noKey("");
    CHECK(noKey.export_locations_v5(options) == CRoute4Me::ERR_SYNTAX);
    for (const auto& bad : {Json::Value(), Json::Value(true), Json::Value("text"), Json::Value(Json::arrayValue)})
        CHECK(sdk.export_locations_v5(bad) == CRoute4Me::ERR_SYNTAX);
    CHECK(transfers == before && sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());

    struct Failure { long http; const char* body; int code; };
    for (const auto& failure : {Failure{303, "", CRoute4Me::ERR_HTTP}, Failure{503, "{}", CRoute4Me::ERR_HTTP},
                                Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{202, "{} trailing", CRoute4Me::ERR_JSON},
                                Failure{200, R"({"errors":["denied"]})", CRoute4Me::ERR_API}}) {
        status = failure.http;
        responseHeaders = status == 303 ? "HTTP/1.1 303 See Other\r\nLocation: https://download.example.invalid/file\r\n\r\n" : "";
        response = failure.body;
        const auto previous = transfers;
        CHECK(sdk.export_locations_v5(options) == failure.code && transfers == previous + 1 && matches(options));
        CHECK(sdk.get_raw_resp() == response);
    }
    CHECK(sdk.get_json_resp()["errors"][0] == "denied");
    status = 200;
    response = "[]";
    CHECK(sdk.get_locations_export_columns_v5(options) == 0 && sdk.get_json_resp().isArray());
    CHECK(captured.url == "https://wh.route4me.com/modules/api/v5.0/address-book/locations/export/columns?api_key=key%26value");
    CHECK(!usedHeaderCallback && detached());
    return true;
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value", true);
        passed = requests(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
