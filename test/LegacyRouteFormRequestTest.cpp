#include "SimulatedCurl.h"

#include <iostream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "Legacy route form check failed at line " << __LINE__ << '\n'; return false; } } while (false)
const char* root = "https://api.route4me.com/actions/route/";

int call(CRoute4Me& sdk, bool raw)
{
    return raw ? sdk.export_route_legacy("r /&+") : sdk.rename_route("r /&+", "caf\xc3\xa9 &+");
}

bool matches(bool raw)
{
    CHECK(captured.method == "POST" && !usedMime && !usedHeaderCallback && detached());
    CHECK(captured.url == std::string(root) + (raw ? "export_current_route.php?api_key=key%26value"
                                                  : "rename_route.php?api_key=key%26value&format=json"));
    CHECK(captured.payload == (raw ? "route_id=r%20%2F%26%2B&strExportFormat=csv"
                                  : "route_id=r%20%2F%26%2B&route_name=caf%C3%A9%20%26%2B"));
    return raw ? captured.headers.empty() : captured.headers ==
        std::vector<std::string>{"Content-Type: application/x-www-form-urlencoded", "Accept: application/json"};
}

bool requests(CRoute4Me& sdk)
{
    response = R"({"success":true,"error":null,"extra":[null,"same","same"]})";
    CHECK(call(sdk, false) == 0 && matches(false) && sdk.get_raw_resp() == response);
    CHECK(sdk.get_json_resp()["extra"].size() == 3);
    response = std::string("A\0B\r\n", 5);
    CHECK(call(sdk, true) == 0 && matches(true) && sdk.get_raw_resp() == response && sdk.get_json_resp().isNull());
    CHECK(sdk.export_route_legacy(std::string("r\0id", 4), "x+y /&") == 0);
    CHECK(captured.payload == "route_id=r%00id&strExportFormat=x%2By%20%2F%26");
    response = R"({"success":true})";
    CHECK(sdk.rename_route(std::string("r\0id", 4), std::string("n\0ame", 5)) == 0);
    CHECK(captured.payload == "route_id=r%00id&route_name=n%00ame");
    response.clear();
    CHECK(call(sdk, true) == 0 && sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    // Public string parameters can refer to the previous response buffer.
    response = "prior route"; CHECK(call(sdk, true) == 0);
    response = R"({"success":true})";
    CHECK(sdk.rename_route(sdk.get_raw_resp(), "new") == 0);
    return captured.payload == "route_id=prior%20route&route_name=new";
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    CHECK(sdk.rename_route("", "name") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.rename_route("id", "") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.export_route_legacy("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.export_route_legacy("id", "") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    CRoute4Me emptyKey(""), badKey("escape-failure");
    for (bool raw : {false, true}) {
        CHECK(call(emptyKey, raw) == CRoute4Me::ERR_PARAM);
        CHECK(call(badKey, raw) == CRoute4Me::ERR_CURL);
        CHECK((raw ? sdk.export_route_legacy("escape-failure") : sdk.rename_route("escape-failure", "name")) == CRoute4Me::ERR_CURL);
        CHECK((raw ? sdk.export_route_legacy("id", "escape-failure") : sdk.rename_route("id", "escape-failure")) == CRoute4Me::ERR_CURL);
    }
    return before == transfers && detached();
}

bool failuresAndReuse(CRoute4Me& sdk)
{
    for (bool raw : {false, true}) {
        for (long code : {302L, 403L, 503L}) {
            status = 200; response = R"({"success":true})"; CHECK(call(sdk, raw) == 0);
            status = code; response = "failure bytes";
            CHECK(call(sdk, raw) == CRoute4Me::ERR_HTTP && sdk.get_raw_resp() == response && sdk.get_json_resp().isNull() && detached());
        }
        status = 200; response = R"({"success":true})"; transferResult = CURLE_RECV_ERROR;
        CHECK(call(sdk, raw) == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK; failInfo = true;
        CHECK(call(sdk, raw) == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false; failSetopt = true; const auto before = transfers;
        CHECK(call(sdk, raw) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call(sdk, raw) == 0 && matches(raw));
    }
    struct Failure { const char* body; int error; };
    for (const auto& bad : {Failure{"", CRoute4Me::ERR_CURL_EMPTY}, Failure{"{", CRoute4Me::ERR_JSON},
            Failure{"{} trailing", CRoute4Me::ERR_JSON}, Failure{"{\"success\":true,\"success\":false}", CRoute4Me::ERR_JSON},
            Failure{"null", CRoute4Me::ERR_JSON}, Failure{"[]", CRoute4Me::ERR_JSON}, Failure{"{}", CRoute4Me::ERR_JSON},
            Failure{"{\"success\":1}", CRoute4Me::ERR_JSON}, Failure{"{\"success\":\"true\"}", CRoute4Me::ERR_JSON},
            Failure{"{\"success\":false,\"error\":\"retained\"}", CRoute4Me::ERR_API},
            Failure{"{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
        response = R"({"success":true,"stale":true})"; CHECK(call(sdk, false) == 0);
        response = bad.body;
        CHECK(call(sdk, false) == bad.error && sdk.get_err_code() == bad.error && sdk.get_raw_resp() == response && detached());
        CHECK(!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("stale"));
    }
    Json::Value ids(Json::arrayValue); ids.append(1);
    status = 202; response.clear(); responseHeaders = "HTTP/1.1 202 Accepted\r\nx-job-id: prior\r\nLocation: /prior\r\n\r\n";
    CHECK(sdk.remove_address_book_contacts_by_ids_v5(ids) == 0 && usedHeaderCallback && detached());
    status = 200; response = R"({"success":true})";
    CHECK(call(sdk, false) == 0 && matches(false) && !sdk.get_json_resp().isMember("jobId"));
    response = "{not JSON export bytes";
    CHECK(call(sdk, true) == 0 && matches(true) && sdk.get_json_resp().isNull());
    CHECK(call(sdk, false) == CRoute4Me::ERR_JSON);
    response = "{}"; CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    CHECK(sdk.export_route_v5("id") == 0 && captured.url.find("/route-export/id/export?") != std::string::npos);
    response = R"({"success":true})";
    return call(sdk, false) == 0 && matches(false);
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk) && validation(sdk) && failuresAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
