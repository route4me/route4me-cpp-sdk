#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)

using ListCall = int (CRoute4Me::*)(const Json::Value&);
const ListCall calls[] = {&CRoute4Me::get_locations_list_v5, &CRoute4Me::get_customers_list_v5};
const char* paths[] = {"address-book/locations/list", "customers/list"};

bool matches(unsigned operation, const Json::Value& body)
{
    CHECK(captured.method == "POST");
    CHECK(captured.url == std::string("https://wh.route4me.com/modules/api/v5.0/") + paths[operation] + "?api_key=key%26value");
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
    for (unsigned operation = 0; operation != 2; ++operation) {
        Json::Value options(Json::objectValue);
        options["page"] = 1;
        options["per_page"] = 10;
        options["filters"]["search_query"] = "Caf\xc3\xa9 /&+?";
        options["filters"]["root_member_id"].append(Json::UInt64(5000000000ULL));
        options["filters"]["customer_id"].append("00123");
        if (operation == 0) {
            options["order_by"][0].append("address_alias");
            options["order_by"][0].append("asc");
            options["selected_fields"].append("address_id");
            options["selected_areas"][0]["type"] = "circle";
            options["selected_areas"][0]["coordinates"].append(-73.5);
        } else {
            options["order_by"].append("name");
            options["fields"].append("customer_id");
        }
        options["api_key"] = "body-only";
        options["extension"]["null"] = Json::Value();
        options["extension"]["empty"] = "";
        options["extension"]["flag"] = false;
        options["extension"]["ids"].append(Json::UInt64(18446744073709551615ULL));
        options["extension"]["ids"].append(Json::UInt64(18446744073709551615ULL));
        const auto original = options;
        response = operation == 0 ? "{\"items\":[{\"address_id\":7,\"lng\":-73.5}],\"total_items_count\":101,\"extra\":null}" :
                                   "{\"items\":[{\"customer_id\":\"00123\"}],\"extra\":{\"count\":101}}";
        const auto before = transfers;
        CHECK((sdk.*calls[operation])(options) == 0 && transfers == before + 1);
        CHECK(options == original && matches(operation, original));
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["items"].size() == 1);
        CHECK(sdk.get_json_resp().isMember("extra"));
        if (operation == 0) CHECK(sdk.get_json_resp()["total_items_count"] == 101);
        options = Json::Value(Json::objectValue);
        response = "{\"items\":[],\"total_items_count\":0}";
        CHECK((sdk.*calls[operation])(options) == 0 && matches(operation, options));
        CHECK(sdk.get_json_resp()["items"].empty());
    }
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (auto call : calls) {
        for (const auto& bad : {Json::Value(), Json::Value("text"), Json::Value(1), Json::Value(true), Json::Value(Json::arrayValue)})
            CHECK((sdk.*call)(bad) == CRoute4Me::ERR_SYNTAX);
        CRoute4Me badKey("escape-failure");
        CHECK((badKey.*call)(Json::Value(Json::objectValue)) == CRoute4Me::ERR_CURL);
    }
    CHECK(transfers == before && detached());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    const Json::Value options(Json::objectValue);
    for (auto call : calls) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{401, "{}", CRoute4Me::ERR_HTTP},
                Failure{406, "{}", CRoute4Me::ERR_HTTP}, Failure{503, "{}", CRoute4Me::ERR_HTTP},
                Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "bad JSON", CRoute4Me::ERR_JSON},
                Failure{200, "{} trailing", CRoute4Me::ERR_JSON}, Failure{200, "{\"items\":[],\"items\":[]}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = "{\"stale\":true}";
            CHECK((sdk.*call)(options) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK((sdk.*call)(options) == failure.error && transfers == before + 1);
            CHECK(!sdk.get_json_resp().isMember("stale") && sdk.get_raw_resp() == response && detached());
        }
        status = 200; response = "{\"items\":[]}";
        transferResult = CURLE_RECV_ERROR;
        CHECK((sdk.*call)(options) == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK((sdk.*call)(options) == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        CHECK((sdk.*call)(options) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK((sdk.*call)(options) == 0);
    }
    Json::Value ids(Json::arrayValue);
    ids.append("vehicle");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = "{\"items\":[]}";
    CHECK(sdk.get_locations_list_v5(options) == 0 && matches(0, options));
    CHECK(!sdk.get_json_resp().isMember("jobId"));
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_address_book_contacts() == 0 && sdk.get_json_resp()["legacy"] == true);
    CHECK(captured.url == "https://www.route4me.com/api.v4/address_book.php?api_key=key%26value&limit=10&offset=0");
    CHECK(captured.method == "GET" && captured.payload.empty() && captured.headers.empty() && detached());
    responseHeaders.clear(); status = 200; response = "{\"items\":[]}";
    return sdk.get_customers_list_v5(options) == 0 && matches(1, options);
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
