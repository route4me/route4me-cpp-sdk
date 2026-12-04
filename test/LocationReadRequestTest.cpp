#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Check failed at line " << __LINE__ << ": " << #condition << '\n'; return false; } } while (false)
using ReadCall = int (CRoute4Me::*)(const Json::Value&);
const ReadCall calls[] = {&CRoute4Me::get_locations_combined_v5, &CRoute4Me::get_locations_clustering_v5,
    &CRoute4Me::get_locations_heatmap_v5, &CRoute4Me::get_locations_territories_v5,
    &CRoute4Me::get_locations_export_columns_v5};
const char* paths[] = {"list/combined", "clustering", "heatmap", "territories", "export/columns"};
const char* replies[] = {
    R"({"data":{"items":[{"address_id":5000000000,"lng":-73.5}],"total_items_count":101,"groups_subtotals":{"001":2}},"config":{"columns":[{"id":"address_id","sortable":true}],"columns_configurator_key":"key"},"extra":null})",
    R"({"clusters":[{"cluster":{"lat":40.5,"lng":-73.5,"bounding_box":{"top":41,"left":-74},"locations_count":2}}],"locations":[{"address_id":5000000000}],"with_clusters":true,"extra":{"wide":18446744073709551615}})",
    R"({"data":[[40.5,-73.5,0.25],[40.5,-73.5,0.25]],"fields":["lat","lng","intensity"],"extra":false})",
    R"({"items":[{"territory_id":"001","locations_count":5000000000}],"current_page_index":0,"total_items_count":101,"current_sorting":[["territory_name","asc"]],"subtotals":[{"label":"Count","field":"locations_count"}],"extra":null})",
    R"([{"field_name":"address_id","field_title":"ID","group":"location","scope":"all","allowed":false,"extra":{"wide":18446744073709551615}}])"
};

Json::Value parse(const std::string& text)
{
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value value;
    std::string errors;
    std::istringstream input(text);
    if (!Json::parseFromStream(reader, input, &value, &errors)) return Json::Value();
    return value;
}

bool matches(unsigned operation, const Json::Value& options)
{
    CHECK(captured.method == "POST");
    CHECK(captured.url == std::string("https://wh.route4me.com/modules/api/v5.0/address-book/locations/") + paths[operation] + "?api_key=key%26value");
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(parse(captured.payload) == options && !usedMime && !usedHeaderCallback && detached());
    return true;
}

bool requests(CRoute4Me& sdk)
{
    for (unsigned operation = 0; operation != 5; ++operation) {
        Json::Value options(Json::objectValue);
        options["filters"]["search_query"] = "Caf\xc3\xa9 /&+?";
        options["filters"]["address_id"].append(Json::Int64(5000000000LL));
        options["filters"]["facility_ids"].append("001");
        options["filters"]["bounding_box"]["left"] = -73.5;
        options["page"] = 1; options["per_page"] = 10;
        options["order_by"][0].append("address_alias"); options["order_by"][0].append("asc");
        options["selected_fields"].append("address_id");
        if (operation == 1) { options["clustering"]["zoom"] = 10; options["with_clusters"] = false; }
        if (operation == 2) options["zoom"] = 0;
        if (operation == 3) { options["territories_page"] = 1; options["territories_per_page"] = 10; }
        if (operation == 4) options["address_ids"].append(Json::Int64(5000000000LL));
        options["api_key"] = "body-only";
        options["extension"]["null"] = Json::Value();
        options["extension"]["nul"] = std::string("a\0b", 3);
        options["extension"]["ids"].append(Json::UInt64(18446744073709551615ULL));
        options["extension"]["ids"].append(Json::UInt64(18446744073709551615ULL));
        const auto original = options;
        response = replies[operation];
        const auto before = transfers;
        CHECK((sdk.*calls[operation])(options) == 0 && transfers == before + 1);
        CHECK(options == original && matches(operation, original));
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp() == parse(response));
        // No model property is invented when an object response omits it.
        response = operation == 4 ? "[]" : "{}";
        options = Json::Value(Json::objectValue);
        CHECK((sdk.*calls[operation])(options) == 0 && matches(operation, options));
        CHECK(sdk.get_json_resp().empty() && sdk.get_raw_resp() == response);
    }
    return true;
}

bool validation(CRoute4Me& sdk)
{
    for (auto call : calls) {
        for (const auto& bad : {Json::Value(), Json::Value("text"), Json::Value(1), Json::Value(true), Json::Value(Json::arrayValue)}) {
            const auto before = transfers;
            CHECK((sdk.*call)(bad) == CRoute4Me::ERR_SYNTAX && transfers == before);
            CHECK(sdk.get_json_resp().empty() && sdk.get_raw_resp().empty());
        }
        const Json::Value options(Json::objectValue);
        CRoute4Me emptyKey("");
        const auto before = transfers;
        CHECK((emptyKey.*call)(options) == CRoute4Me::ERR_SYNTAX);
        CRoute4Me badKey("escape-failure");
        CHECK((badKey.*call)(options) == CRoute4Me::ERR_CURL && transfers == before && detached());
    }
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    const Json::Value options(Json::objectValue);
    for (unsigned operation = 0; operation != 5; ++operation) {
        status = 200; response = R"({"filters":{"search_query":"prior"},"page":1})";
        CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
        const Json::Value prior(sdk.get_json_resp());
        response = replies[operation];
        CHECK((sdk.*calls[operation])(sdk.get_json_resp()) == 0 && matches(operation, prior));
        response = R"({"request":{"filters":{"search_query":"child"},"page":2}})";
        CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
        const Json::Value child(sdk.get_json_resp()["request"]);
        response = replies[operation];
        CHECK((sdk.*calls[operation])(sdk.get_json_resp()["request"]) == 0 && matches(operation, child));
        for (const char* scalar : {"true", "7", "\"opaque\""}) {
            status = 200; response = scalar;
            CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
            response = replies[operation];
            CHECK((sdk.*calls[operation])(options) == 0 && matches(operation, options));
            response = scalar;
            CHECK(sdk.get_device_tracking_history_v5("vehicle") == 0);
            const auto before = transfers;
            CHECK((sdk.*calls[operation])(Json::Value()) == CRoute4Me::ERR_SYNTAX && transfers == before);
            CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty() && detached());
        }
    }
    for (unsigned operation = 0; operation != 5; ++operation) {
        const auto call = calls[operation];
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{401, "{}", CRoute4Me::ERR_HTTP},
                Failure{406, "{\"errors\":[\"invalid\"]}", CRoute4Me::ERR_HTTP}, Failure{503, "{}", CRoute4Me::ERR_HTTP},
                Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{202, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "invalid", CRoute4Me::ERR_JSON},
                Failure{200, "{} trailing", CRoute4Me::ERR_JSON}, Failure{200, "{\"data\":[],\"data\":[]}", CRoute4Me::ERR_JSON},
                Failure{200, "true", CRoute4Me::ERR_JSON}, Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = replies[operation];
            CHECK((sdk.*call)(options) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK((sdk.*call)(options) == failure.error && transfers == before + 1);
            CHECK(sdk.get_raw_resp() == response && detached());
        }
        status = 200; response = operation == 4 ? "{}" : "[]";
        CHECK((sdk.*call)(options) == CRoute4Me::ERR_API && sdk.get_raw_resp() == response);
        response = replies[operation]; transferResult = CURLE_RECV_ERROR;
        CHECK((sdk.*call)(options) == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK; failInfo = true;
        CHECK((sdk.*call)(options) == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false; failSetopt = true;
        const auto before = transfers;
        CHECK((sdk.*call)(options) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK((sdk.*call)(options) == 0 && matches(operation, options));
    }
    Json::Value ids(Json::arrayValue); ids.append("vehicle");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = replies[4];
    CHECK(sdk.get_locations_export_columns_v5(options) == 0 && matches(4, options));
    status = 204; response.clear();
    CHECK(sdk.delete_customer_v5("id") == 0);
    CHECK(sdk.get_locations_heatmap_v5(options) == CRoute4Me::ERR_CURL_EMPTY);
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_address_book_contacts() == 0 && captured.headers.empty() && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/address_book.php?api_key=key%26value&limit=10&offset=0");
    status = 200; response = "{\"items\":[]}"; responseHeaders.clear();
    CHECK(sdk.get_locations_list_v5(options) == 0);
    CHECK(captured.url == "https://wh.route4me.com/modules/api/v5.0/address-book/locations/list?api_key=key%26value");
    response = replies[0];
    return sdk.get_locations_combined_v5(options) == 0 && matches(0, options);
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
