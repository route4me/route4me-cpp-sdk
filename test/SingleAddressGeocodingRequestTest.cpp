#include "SimulatedCurl.h"

#include <iostream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)

bool request(CRoute4Me& sdk)
{
    response = "[{\"address\":\"Fixture result\",\"lat\":40.5,\"lng\":-74.25,\"extension\":null}]";
    const std::string text = "Caf\xc3\xa9 / Main & 2nd + #4?";
    const auto before = transfers;
    CHECK(sdk.geocode_address(text.c_str()) == 0 && transfers == before + 1);
    CHECK(text == "Caf\xc3\xa9 / Main & 2nd + #4?");
    CHECK(captured.url == "https://api.route4me.com/api/address.php?address=Caf%C3%A9%20%2F%20Main%20%26%202nd%20%2B%20%234%3F&api_key=key%26value&detailed=true&format=json");
    CHECK(captured.method == "GET" && captured.payload.empty() && !usedMime && !usedHeaderCallback && detached());
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp().isArray());
    CHECK(sdk.get_json_resp()[0]["lat"] == 40.5 && sdk.get_json_resp()[0]["extension"].isNull());
    response = "[]";
    CHECK(sdk.geocode_address("No match fixture") == 0 && sdk.get_json_resp().isArray() && sdk.get_json_resp().empty());
    response = "{\"status\":\"not_found\",\"extension\":{\"count\":0}}";
    CHECK(sdk.geocode_address("No match fixture") == 0 && sdk.get_json_resp()["status"] == "not_found");
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    CHECK(sdk.geocode_address(nullptr) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.geocode_address("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.geocode_address("escape-failure") == CRoute4Me::ERR_CURL);
    CRoute4Me badKey("escape-failure");
    CHECK(badKey.geocode_address("Fixture address") == CRoute4Me::ERR_CURL);
    CHECK(transfers == before && detached());
    return true;
}

bool distance(CRoute4Me& sdk)
{
    const auto before = transfers;
    CHECK(sdk.calculate_distance("", "B") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.calculate_distance("A", "") == CRoute4Me::ERR_PARAM && transfers == before);
    for (const char* text : {"12.5", "Missing or invalid start and end address."}) {
        response = text;
        CHECK(sdk.calculate_distance("A & B", "C/D") == 0 && sdk.get_raw_resp() == text);
        CHECK(captured.url == "https://api.route4me.com/api/distance.php?api_key=key%26value&end=C%2FD&start=A%20%26%20B");
        CHECK(captured.method == "GET" && captured.payload.empty() && captured.headers.empty() && detached());
        CHECK(sdk.get_json_resp().isNull());
    }
    status = 503;
    response = "temporarily unavailable";
    CHECK(sdk.calculate_distance("A", "B") == CRoute4Me::ERR_HTTP && sdk.get_raw_resp() == response && detached());
    status = 200;
    return true;
}

bool rapidStreetPagination(CRoute4Me& sdk)
{
    response = "[{\"id\":123}]";
    const auto before = transfers;
    const std::string base = "https://rapid.route4me.com/street_data/";
    const std::string query = "?api_key=key%26value";

    CHECK(sdk.get_all_streets() == 0 && captured.url == base + query);
    CHECK(sdk.get_all_streets(10, 5) == 0 && captured.url == base + "5/10/" + query);
    CHECK(sdk.get_street_address(AddressData{"00601", ""}, 5, 10) == 0);
    CHECK(captured.url == base + "zipcode/00601/5/10/" + query);
    CHECK(sdk.get_street_address(AddressData{"00601", "17"}, 5, 10) == 0);
    CHECK(captured.url == base + "service/00601/17/5/10/" + query);
    CHECK(captured.method == "GET" && captured.payload.empty() && detached());
    CHECK(transfers == before + 4 && sdk.get_json_resp()[0]["id"].asInt() == 123);
    return true;
}

bool autocomplete(CRoute4Me& sdk)
{
    const std::string base = "https://api.route4me.com/autocomplete.php?address=Main%20%26%20East&api_key=key%26value";
    const auto before = transfers;
    CHECK(sdk.autocomplete_address("", true, false) == CRoute4Me::ERR_PARAM && transfers == before);
    response = R"([{"name":"Fixture","coordinates":[1,2],"extension":null}])";
    CHECK(sdk.autocomplete_address("Main & East", true, false) == 0);
    CHECK(captured.method == "GET" && captured.url == base + "&include_ab=true&include_orders=false");
    CHECK(captured.payload.empty() && sdk.get_json_resp()[0]["name"] == "Fixture" && sdk.get_raw_resp() == response);
    response = "[]";
    CHECK(sdk.autocomplete_address("Main & East", false, true) == 0);
    CHECK(captured.url == base + "&include_ab=false&include_orders=true" && sdk.get_json_resp().isArray());
    status = 503;
    CHECK(sdk.autocomplete_address("Main & East", false, false) == CRoute4Me::ERR_HTTP);
    status = 200;
    response = "[] trailing";
    CHECK(sdk.autocomplete_address("Main & East", true, true) == CRoute4Me::ERR_JSON);
    CHECK(detached() && transfers == before + 4);
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    struct Failure { long http; const char* body; int error; };
    for (const auto& failure : {Failure{302, "[]", CRoute4Me::ERR_HTTP}, Failure{403, "[]", CRoute4Me::ERR_HTTP},
            Failure{503, "[]", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
            Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "[] trailing", CRoute4Me::ERR_JSON},
            Failure{200, "not JSON", CRoute4Me::ERR_JSON}, Failure{200, "{\"lat\":1,\"lat\":2}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
        status = 200; response = "{\"stale\":true}";
        CHECK(sdk.geocode_address("Fixture") == 0);
        status = failure.http; response = failure.body;
        const auto before = transfers;
        CHECK(sdk.geocode_address("Fixture") == failure.error && transfers == before + 1);
        CHECK(!sdk.get_json_resp().isMember("stale") && sdk.get_raw_resp() == response && detached());
    }
    status = 200; response = "[]";
    transferResult = CURLE_RECV_ERROR;
    CHECK(sdk.geocode_address("Fixture") == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull() && detached());
    transferResult = CURLE_OK;
    failInfo = true;
    CHECK(sdk.geocode_address("Fixture") == CRoute4Me::ERR_CURL_RESP && detached());
    failInfo = false;
    failSetopt = true;
    const auto before = transfers;
    CHECK(sdk.geocode_address("Fixture") == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
    failSetopt = false;
    CHECK(sdk.geocode_address("Fixture") == 0 && sdk.get_json_resp().isArray());
    // Existing geocoder and rapid street-data operations retain separate paths.
    response = "{\"legacy\":true}"; status = 503;
    CHECK(sdk.batch_geocoding("Fixture", "json") == 0);
    CHECK(captured.url == "https://www.route4me.com/api/geocoder.php?addresses=Fixture&api_key=key%26value&format=json");
    CHECK(captured.method == "POST" && captured.headers.empty() && captured.payload.empty());
    CHECK(sdk.get_street_address(123) == 0);
    CHECK(captured.url == "https://rapid.route4me.com/street_data/123/?api_key=key%26value");
    CHECK(captured.method == "GET" && captured.headers.empty() && captured.payload.empty() && detached());
    status = 200; response = "[]";
    return sdk.geocode_address("Fixture") == 0 && detached();
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = request(sdk) && validation(sdk) && distance(sdk) && autocomplete(sdk) &&
                 rapidStreetPagination(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
