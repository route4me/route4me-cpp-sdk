#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)

bool matches(const char* id)
{
    CHECK(captured.method == "POST");
    CHECK(captured.url == "https://api.route4me.com/api/address_book/save_geocoded.php?api_key=key%26value");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(detached() && !usedHeaderCallback && !usedMime);
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value decoded;
    std::string errors;
    std::istringstream input(captured.payload);
    CHECK(Json::parseFromStream(reader, input, &decoded, &errors));
    CHECK(decoded.isObject() && decoded.size() == 1);
    CHECK(decoded["optimization_problem_id"].isString() && decoded["optimization_problem_id"] == id);
    return true;
}

bool requests(CRoute4Me& sdk)
{
    response = "{\"status\":true,\"optimization_problem_id\":\"returned\",\"address_count\":5000000000,\"extension\":null}";
    for (const char* id : {"00000000000000000000000000000000", "001234", "id /&+?\"\\\n caf\xc3\xa9"}) {
        const auto before = transfers;
        CHECK(sdk.save_geocoded_addresses(id) == 0 && transfers == before + 1 && matches(id));
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["status"] == true);
        CHECK(sdk.get_json_resp()["optimization_problem_id"] == "returned");
        CHECK(sdk.get_json_resp()["address_count"].asInt64() == 5000000000LL);
        CHECK(sdk.get_json_resp().isMember("extension"));
    }
    const auto before = transfers;
    CHECK(sdk.save_geocoded_addresses(nullptr) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.save_geocoded_addresses("") == CRoute4Me::ERR_PARAM);
    CHECK(!sdk.get_err_msg().empty() && transfers == before);
    CRoute4Me badKey("escape-failure");
    CHECK(badKey.save_geocoded_addresses("id") == CRoute4Me::ERR_CURL && transfers == before && detached());
    // IDs are JSON strings, not URL components or unquoted JSON fragments.
    CHECK(sdk.save_geocoded_addresses("escape-failure") == 0 && matches("escape-failure"));
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (long code : {302L, 400L, 503L}) {
        status = code;
        response = "{\"status\":true}";
        CHECK(sdk.save_geocoded_addresses("id") == CRoute4Me::ERR_HTTP && sdk.get_json_resp().isNull() && detached());
    }
    status = 200;
    for (const char* invalid : {"not JSON", "{} trailing", "{\"status\":true,\"status\":false}"}) {
        response = invalid;
        CHECK(sdk.save_geocoded_addresses("id") == CRoute4Me::ERR_JSON && sdk.get_json_resp().isNull() && detached());
    }
    for (const char* invalid : {"{}", "[]", "{\"status\":null}", "{\"status\":1}", "{\"status\":\"true\"}"}) {
        response = invalid;
        CHECK(sdk.save_geocoded_addresses("id") == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response && detached());
    }
    response = "{}";
    CHECK(sdk.save_geocoded_addresses("id") == CRoute4Me::ERR_JSON && sdk.get_json_resp().empty());
    response = "{\"status\":false,\"message\":\"not saved\"}";
    CHECK(sdk.save_geocoded_addresses("id") == CRoute4Me::ERR_API && sdk.get_json_resp()["status"] == false);
    CHECK(sdk.get_json_resp()["message"] == "not saved" && sdk.get_raw_resp() == response);
    response = "{\"status\":true,\"errors\":[\"denied\"]}";
    CHECK(sdk.save_geocoded_addresses("id") == CRoute4Me::ERR_API && sdk.get_json_resp()["errors"][0] == "denied");
    for (long code : {200L, 202L, 204L}) {
        status = code;
        response.clear();
        CHECK(sdk.save_geocoded_addresses("id") == CRoute4Me::ERR_CURL_EMPTY && sdk.get_json_resp().isNull());
    }
    status = 200;
    response = "{\"status\":true}";
    CHECK(sdk.save_geocoded_addresses("id") == 0);
    transferResult = CURLE_RECV_ERROR;
    CHECK(sdk.save_geocoded_addresses("id") == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull() && detached());
    transferResult = CURLE_OK;
    failInfo = true;
    CHECK(sdk.save_geocoded_addresses("id") == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull() && detached());
    failInfo = false;
    failSetopt = true;
    const auto before = transfers;
    CHECK(sdk.save_geocoded_addresses("id") == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
    failSetopt = false;
    CHECK(sdk.save_geocoded_addresses("recovery") == 0 && matches("recovery"));

    // Saving does not change the old upload response behavior, endpoint or body.
    Json::Value rows(Json::arrayValue);
    rows.append(Json::Value(Json::arrayValue));
    rows[0].append("fixture address");
    const auto original = rows;
    status = 503;
    response = "{\"status\":false,\"legacy\":true}";
    CHECK(sdk.upload_geocoding_addresses(rows) == 0 && rows == original && sdk.get_json_resp()["legacy"] == true);
    CHECK(captured.url == "https://www.route4me.com/actions/upload/json-geocode.php?api_key=key%26value");
    CHECK(captured.method == "POST" && detached());
    response = "{\"legacy\":true}";
    CHECK(sdk.get_order("id") == 0 && captured.method == "GET" && captured.payload.empty() && captured.headers.empty());
    status = 200;
    response = "{\"status\":true}";
    CHECK(sdk.save_geocoded_addresses("id") == 0 && matches("id"));
    return true;
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
