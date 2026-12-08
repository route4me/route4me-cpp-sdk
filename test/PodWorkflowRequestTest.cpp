#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(x) do { if (!(x)) { std::cerr << "POD check failed at line " << __LINE__ << ": " << #x << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/workflows";
const char* methods[] = {"POST", "GET", "GET", "PUT", "DELETE"};
const char* replies[] = {
    R"({"data":{"workflow_id":"id","is_enabled":false,"done_actions":[{"type":"signeeName","required":true}]},"extension":null})",
    R"({"data":[{"workflow_id":"id"},{"workflow_id":"id"}],"next_page_cursor":"opaque/+?","total_items_count":5000000000,"extension":null})",
    R"({"data":{"workflow_id":"id","root_member_id":5000000000,"is_enabled":false},"extension":null})",
    R"({"data":{"workflow_id":"id","is_default":false},"extension":null})",
    R"({"status":true,"extension":null})"
};

Json::Value workflow()
{
    Json::Value body(Json::objectValue);
    body["workflow_id"] = "caller-id";
    body["root_member_id"] = Json::Int64(5000000000LL);
    body["is_enabled"] = false; body["is_default"] = true;
    body["title"] = std::string("caf\xc3\xa9\0title", 11);
    Json::Value action(Json::objectValue);
    action["type"] = "signeeName"; action["required"] = false; action["options"] = Json::Value();
    body["done_actions"].append(action); body["done_actions"].append(action);
    body["failed_actions"] = Json::Value(Json::arrayValue);
    body["extension"]["wide"] = std::numeric_limits<Json::UInt64>::max();
    body["extension"]["zero"] = 0;
    return body;
}

int call(CRoute4Me& sdk, int op, const std::string& id = "id")
{
    switch (op) {
    case 0: return sdk.create_pod_workflow(workflow());
    case 1: return sdk.get_pod_workflows();
    case 2: return sdk.get_pod_workflow(id);
    case 3: return sdk.update_pod_workflow(id, workflow());
    default: return sdk.delete_pod_workflow(id);
    }
}

bool matches(int op, const std::string& suffix)
{
    CHECK(captured.method == methods[op] && captured.url == base + suffix);
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedHeaderCallback && !usedMime && detached());
    if (op == 0 || op == 3) {
        std::istringstream input(captured.payload);
        Json::CharReaderBuilder reader;
        Json::Value parsed;
        std::string errors;
        CHECK(Json::parseFromStream(reader, input, &parsed, &errors) && parsed == workflow());
    } else CHECK(captured.payload.empty());
    return true;
}

bool requests(CRoute4Me& sdk)
{
    const auto body = workflow(), original = body;
    for (int op = 0; op < 5; ++op) {
        response = replies[op]; const auto before = transfers;
        CHECK(call(sdk, op) == 0 && transfers == before + 1);
        CHECK(matches(op, std::string(op < 2 ? "" : "/id") + "?api_key=key%26value"));
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp().isMember("extension"));
    }
    response = replies[0]; CHECK(sdk.create_pod_workflow(body) == 0 && body == original);
    response = replies[3]; CHECK(sdk.update_pod_workflow("different-path-id", body) == 0 && body == original);
    CHECK(matches(3, "/different-path-id?api_key=key%26value"));
    for (int op : {2, 3, 4}) {
        for (const auto& id : {std::pair<std::string, std::string>{".", "%2E"}, {"..", "%2E%2E"},
                {"id /&+?#", "id%20%2F%26%2B%3F%23"}, {"caf\xc3\xa9", "caf%C3%A9"},
                {std::string("a\0b", 3), "a%00b"}}) {
            response = replies[op];
            CHECK(call(sdk, op, id.first) == 0 && matches(op, "/" + id.second + "?api_key=key%26value"));
        }
    }
    Json::Value options(Json::objectValue), pair(Json::arrayValue);
    options["api_key"] = "ignored"; options["cursor"] = std::string("a\0b", 3);
    options["per_page"] = std::numeric_limits<Json::UInt64>::max(); options["search_query"] = "caf\xc3\xa9 &+";
    pair.append("title &"); pair.append("asc"); options["order_by"].append(pair);
    options["order_by"].append(pair);
    const auto saved = options;
    response = replies[1]; const auto before = transfers;
    CHECK(sdk.get_pod_workflows(options) == 0 && transfers == before + 1 && options == saved);
    CHECK(matches(1, "?api_key=key%26value&cursor=a%00b&order_by%5B0%5D%5B0%5D=title%20%26&order_by%5B0%5D%5B1%5D=asc&order_by%5B1%5D%5B0%5D=title%20%26&order_by%5B1%5D%5B1%5D=asc&per_page=18446744073709551615&search_query=caf%C3%A9%20%26%2B"));
    CHECK(sdk.get_json_resp()["data"].size() == 2 && sdk.get_json_resp()["total_items_count"].asUInt64() == 5000000000ULL);
    CHECK(sdk.get_json_resp()["next_page_cursor"] == "opaque/+?");
    options = Json::Value(Json::objectValue); options["per_page"] = -1; options["order_by"] = Json::Value(Json::arrayValue);
    response = R"({"data":[]})";
    CHECK(sdk.get_pod_workflows(options) == 0 && matches(1, "?api_key=key%26value&per_page=-1"));
    return sdk.get_json_resp()["data"].empty();
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (const auto& bad : {Json::Value(), Json::Value(true), Json::Value(1), Json::Value(1.0), Json::Value("text"), Json::Value(Json::arrayValue)}) {
        CHECK(sdk.create_pod_workflow(bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.update_pod_workflow("id", bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.get_pod_workflows(bad) == CRoute4Me::ERR_PARAM_TP);
        CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull());
    }
    for (const auto& bad : {Json::Value(), Json::Value(true), Json::Value(1.0), Json::Value("1"), Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
        Json::Value options(Json::objectValue); options["per_page"] = bad;
        CHECK(sdk.get_pod_workflows(options) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const char* key : {"cursor", "search_query"}) {
        Json::Value options(Json::objectValue); options[key] = 1;
        CHECK(sdk.get_pod_workflows(options) == CRoute4Me::ERR_PARAM_TP);
    }
    for (const char* raw : {"null", "{}", "1", "[[]]", "[[\"title\"]]", "[[\"title\",1]]", "[[\"title\",\"asc\",\"extra\"]]"}) {
        Json::Value options(Json::objectValue), order;
        std::istringstream input(raw); Json::CharReaderBuilder reader; std::string errors;
        CHECK(Json::parseFromStream(reader, input, &order, &errors));
        options["order_by"] = order;
        CHECK(sdk.get_pod_workflows(options) == CRoute4Me::ERR_PARAM_TP);
    }
    Json::Value unknown(Json::objectValue); unknown["offset"] = 1;
    CHECK(sdk.get_pod_workflows(unknown) == CRoute4Me::ERR_PARAM);
    CRoute4Me missingKey(""), badKey("escape-failure");
    for (int op = 0; op < 5; ++op) {
        CHECK(call(missingKey, op) == CRoute4Me::ERR_PARAM);
        CHECK(call(badKey, op) == CRoute4Me::ERR_CURL);
        if (op >= 2) {
            CHECK(call(sdk, op, "") == CRoute4Me::ERR_PARAM);
            CHECK(call(sdk, op, "escape-failure") == CRoute4Me::ERR_CURL);
        }
    }
    Json::Value escaped(Json::objectValue); escaped["cursor"] = "escape-failure";
    CHECK(sdk.get_pod_workflows(escaped) == CRoute4Me::ERR_CURL);
    return transfers == before && detached();
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (int op = 0; op < 5; ++op) {
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{302, "{}", CRoute4Me::ERR_HTTP}, Failure{404, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{}", CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"x\":1,\"x\":2}", CRoute4Me::ERR_JSON}, Failure{200, "[]", CRoute4Me::ERR_JSON},
                Failure{200, "{}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"data\":null,\"status\":null}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = replies[op]; CHECK(call(sdk, op) == 0);
            status = failure.http; response = failure.body; const auto before = transfers;
            CHECK(call(sdk, op) == failure.error && transfers == before + 1 && detached());
            CHECK(sdk.get_raw_resp() == response && (!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("extension")));
            if (failure.http == 200 && response == "{}") CHECK(sdk.get_json_resp().empty());
        }
        status = 200; response = replies[op]; transferResult = CURLE_RECV_ERROR;
        CHECK(call(sdk, op) == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK; failInfo = true;
        CHECK(call(sdk, op) == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false; failSetopt = true; const auto before = transfers;
        CHECK(call(sdk, op) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false; CHECK(call(sdk, op) == 0 && detached());
    }
    response = R"({"status":false,"detail":"retained"})";
    CHECK(sdk.delete_pod_workflow("id") == CRoute4Me::ERR_API && sdk.get_json_resp()["detail"] == "retained");
    for (const char* wrong : {"{\"status\":1}", "{\"status\":\"true\"}", "{\"data\":{}}"}) {
        response = wrong; CHECK(sdk.delete_pod_workflow("id") == CRoute4Me::ERR_JSON);
    }
    response = R"({"data":[]})"; CHECK(sdk.get_pod_workflow("id") == CRoute4Me::ERR_JSON);
    response = R"({"data":{}})"; CHECK(sdk.get_pod_workflows() == CRoute4Me::ERR_JSON);
    Json::Value ids(Json::arrayValue); ids.append(1);
    status = 202; response.clear(); responseHeaders = "HTTP/1.1 202 Accepted\r\nx-job-id: prior\r\nLocation: /prior\r\n\r\n";
    CHECK(sdk.remove_address_book_contacts_by_ids_v5(ids) == 0 && usedHeaderCallback && detached());
    status = 200; response = replies[1]; responseHeaders.clear();
    CHECK(sdk.get_pod_workflows() == 0 && matches(1, "?api_key=key%26value") && !sdk.get_json_resp().isMember("jobId"));
    response = replies[4]; CHECK(sdk.delete_pod_workflow("id") == 0 && matches(4, "/id?api_key=key%26value"));
    CHECK(sdk.get_subusers() == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    CHECK(captured.url == "https://www.route4me.com/api.v4/user.php?api_key=key%26value");
    response = replies[0];
    return sdk.create_pod_workflow(workflow()) == 0 && matches(0, "?api_key=key%26value");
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
