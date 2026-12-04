#include "CurlRequestCapture.h"
#include "AddressBookSearchRemoval.h"

#include <cstdarg>
#include <cstring>
#include <deque>
#include <iostream>
#include <sstream>
#include <string_view>
#include <utility>
#include <curl/curl.h>
#include <route4me.h>

CapturedRequest capturedRequest;

namespace {
const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/address-book/addresses";
CapturedRequest pending;
std::string customMethod;
curl_write_callback bodyCallback = nullptr, headerCallback = nullptr;
void* bodyContext = nullptr;
void* headerContext = nullptr;
std::string responseBody = "{\"ok\":true}";
std::vector<std::string> responseHeaders;
long responseStatus = 200;
CURLcode transferResult = CURLE_OK;
bool failInfo = false, failHeader = false, rejectEscape = false;
struct Reply {
    std::string body;
    long status = 200;
    CURLcode transfer = CURLE_OK;
    std::vector<std::string> headers;
};
std::deque<Reply> replies;
std::vector<CapturedRequest> requests;
std::vector<bool> jobHeaderCapture;
bool sequence = false, unexpectedRequest = false;

void respond(std::initializer_list<Reply> planned)
{
    replies.assign(planned);
    requests.clear();
    jobHeaderCapture.clear();
    sequence = true;
    unexpectedRequest = false;
    failInfo = failHeader = rejectEscape = false;
}

bool detached()
{
    return !bodyCallback && !headerCallback && !bodyContext && !headerContext;
}

bool matches(const char* method, const std::string& path, const Json::Value& expectedBody = Json::Value(),
             const std::string& query = "api_key=key%26value", const std::string& base = endpoint)
{
    const std::vector<std::string> headers = {"Content-Type: application/json", "Accept: application/json"};
    if (capturedRequest.method != method || capturedRequest.url != base + path + "?" + query ||
        capturedRequest.headers != headers || !detached())
        return false;
    if (expectedBody.isNull())
        return capturedRequest.payload.empty();
    Json::Value actual;
    std::istringstream input(capturedRequest.payload);
    std::string errors;
    return Json::parseFromStream(Json::CharReaderBuilder(), input, &actual, &errors) && actual == expectedBody;
}

Json::Value ids()
{
    Json::Value result(Json::arrayValue);
    result.append(Json::Int64(5000000000LL));
    result.append(Json::UInt64(18446744073709551615ULL));
    return result;
}

bool checkRequests(CRoute4Me& sdk)
{
    if (sdk.get_address_book_contact_v5("123 /?&+#%") != 0 ||
        !matches("GET", "/show", Json::Value(), "address_id=123%20%2F%3F%26%2B%23%25&api_key=key%26value"))
        return false;
    if (sdk.get_address_book_contact_v5("5000000000") != 0 ||
        !matches("GET", "/show", Json::Value(), "address_id=5000000000&api_key=key%26value"))
        return false;
    Json::Value changes(Json::objectValue);
    changes["address_alias"] = "Depot \"West\"";
    changes["member_id"] = Json::Int64(5000000000LL);
    changes["extension"]["enabled"] = false;
    changes["extension"]["nullable"] = Json::Value();
    const auto original = changes;
    if (sdk.create_address_book_contact_v5(Json::Value(Json::arrayValue)) != CRoute4Me::ERR_SYNTAX)
        return false;
    responseStatus = 201;
    responseBody = R"({"data":{"address_id":5000000000,"extension":null}})";
    if (sdk.create_address_book_contact_v5(changes) != 0 || !matches("POST", "", original) ||
        changes != original || sdk.get_json_resp()["data"]["address_id"].asInt64() != 5000000000LL)
        return false;
    responseStatus = 403;
    if (sdk.create_address_book_contact_v5(changes) != CRoute4Me::ERR_HTTP || !detached())
        return false;
    responseStatus = 200;
    responseBody = R"({"ok":true})";
    for (const auto& pair : {std::pair{"123 /?&+#%", "/123%20%2F%3F%26%2B%23%25"},
                             std::pair{".", "/%2E"}, std::pair{"..", "/%2E%2E"}}) {
        if (sdk.update_address_book_contact_v5(pair.first, changes) != 0 || changes != original ||
            !matches("PUT", pair.second, original))
            return false;
    }
    const auto selected = ids();
    const auto originalIds = selected;
    Json::Value expected(Json::objectValue);
    expected["address_ids"] = selected;
    if (sdk.get_address_book_contacts_by_ids_v5(selected) != 0 || selected != originalIds ||
        !matches("POST", "/show", expected))
        return false;
    if (sdk.remove_address_book_contacts_by_ids_v5(selected) != 0 || selected != originalIds ||
        !matches("DELETE", "/delete", expected) || sdk.get_json_resp()["data"]["ok"] != true)
        return false;
    Json::Value filter(Json::objectValue);
    filter["query"] = "Depot";
    filter["bounding_box"] = Json::Value();
    filter["selected_areas"][0]["type"] = "circle";
    filter["selected_areas"][0]["value"]["center"]["lat"] = -33.9;
    filter["selected_areas"][0]["value"]["center"]["lng"] = 151.2;
    filter["selected_areas"][0]["value"]["distance"] = 1000;
    filter["extension"] = false;
    const auto originalFilter = filter;
    expected = Json::Value(Json::objectValue);
    expected["filter"] = filter;
    return sdk.remove_address_book_contacts_by_areas_v5(filter) == 0 && filter == originalFilter &&
           matches("DELETE", "/delete-by-areas", expected);
}

bool checkJobs(CRoute4Me& sdk)
{
    responseStatus = 202;
    responseBody.clear();
    responseHeaders = {"HTTP/1.1 100 Continue\r\n", "Location: stale\r\n", "X-Job-Id: stale\r\n",
                       "HTTP/2 202\r\n", "LoCaTiOn: /jobs/status/abc\r\n", "X-JOB-ID:\tjob-1 \t\r\n", "\r\n"};
    if (sdk.remove_address_book_contacts_by_ids_v5(ids()) != 0 || !detached() || !sdk.get_raw_resp().empty() ||
        sdk.get_json_resp()["status"] != 202 || sdk.get_json_resp()["jobId"] != "job-1" ||
        sdk.get_json_resp()["location"] != "/jobs/status/abc" || !sdk.get_json_resp()["data"].isNull())
        return false;
    responseHeaders = {"HTTP/2 202\r\n", "\r\n"};
    Json::Value filter(Json::objectValue);
    filter["query"] = "Depot";
    if (sdk.remove_address_book_contacts_by_areas_v5(filter) != 0 ||
        sdk.get_json_resp()["jobId"] != "" || sdk.get_json_resp()["location"] != "" || !detached())
        return false;
    responseStatus = 200;
    responseBody = "{\"deleted\":true}";
    responseHeaders = {"HTTP/2 200\r\n", "\r\n"};
    if (sdk.remove_address_book_contacts_by_ids_v5(ids()) != 0 || sdk.get_raw_resp() != responseBody ||
        sdk.get_json_resp()["data"]["deleted"] != true || sdk.get_json_resp()["status"] != 200)
        return false;
    responseHeaders.clear();
    responseBody = "{\"address_id\":42}";
    if (sdk.get_address_book_contact_v5("42") != 0 || sdk.get_json_resp().isMember("jobId") ||
        sdk.get_json_resp()["address_id"] != 42 || !detached())
        return false;
    // Legacy requests retain their original empty-response behavior and headers.
    responseStatus = 202;
    responseBody.clear();
    if (sdk.remove_address_book_contacts("42") != CRoute4Me::ERR_CURL_EMPTY || !detached() ||
        !capturedRequest.headers.empty())
        return false;
    responseStatus = 200;
    responseBody = "{\"ok\":true}";
    if (sdk.get_address_book_contacts_by_text("Depot") != 0 || !detached() ||
        capturedRequest.url != std::string(CRoute4Me::R4_ADDRESS_BOOK) +
            "?api_key=key%26value&limit=10&offset=0&query=Depot" || !capturedRequest.headers.empty())
        return false;
    Json::Value page(Json::objectValue);
    page["offset"] = 20;
    page["limit"] = 5;
    page["query"] = "Depot";
    const auto original = page;
    return sdk.search_address_book_contacts(page) == 0 && page == original && detached() &&
           capturedRequest.url == std::string(CRoute4Me::R4_ADDRESS_BOOK) +
               "?api_key=key%26value&limit=5&offset=20&query=Depot" && capturedRequest.payload.empty() &&
           capturedRequest.headers == std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"};
}

bool checkErrors(CRoute4Me& sdk)
{
    const auto selected = ids();
    for (long status : {404L, 406L, 500L}) {
        responseStatus = status;
        responseBody = status == 404 ? "" : "{\"message\":\"rejected\"}";
        if (sdk.remove_address_book_contacts_by_ids_v5(selected) != CRoute4Me::ERR_HTTP ||
            sdk.get_raw_resp() != responseBody || !sdk.get_json_resp().isNull() || !detached())
            return false;
    }
    responseStatus = 403;
    responseBody = "{\"message\":\"forbidden\"}";
    Json::Value filter(Json::objectValue);
    filter["selected_areas"] = Json::Value(Json::arrayValue);
    if (sdk.remove_address_book_contacts_by_areas_v5(filter) != CRoute4Me::ERR_HTTP ||
        sdk.get_raw_resp() != responseBody || !sdk.get_json_resp().isNull() || !detached())
        return false;
    responseStatus = 200;
    for (const auto& test : {std::pair{"", CRoute4Me::ERR_CURL_EMPTY},
                             std::pair{"invalid JSON", CRoute4Me::ERR_JSON},
                             std::pair{"{} trailing", CRoute4Me::ERR_JSON},
                             std::pair{"{\"errors\":[\"rejected\"]}", CRoute4Me::ERR_API}}) {
        responseBody = test.first;
        if (sdk.remove_address_book_contacts_by_ids_v5(selected) != test.second || !detached())
            return false;
    }
    responseBody = "{\"ok\":true}";
    transferResult = CURLE_COULDNT_CONNECT;
    const int failedTransfer = sdk.remove_address_book_contacts_by_ids_v5(selected);
    transferResult = CURLE_OK;
    failInfo = true;
    const int failedInfo = sdk.remove_address_book_contacts_by_ids_v5(selected);
    failInfo = false;
    failHeader = true;
    const int failedHeader = sdk.remove_address_book_contacts_by_ids_v5(selected);
    failHeader = false;
    return failedTransfer == CRoute4Me::ERR_CURL_RESP && failedInfo == CRoute4Me::ERR_CURL_RESP &&
        failedHeader == CRoute4Me::ERR_CURL_RESP && detached() &&
        sdk.remove_address_book_contacts_by_ids_v5(selected) == 0;
}

template<class Call>
bool rejects(Call call, int expected)
{
    capturedRequest = {};
    return call() == expected && capturedRequest.url.empty() && detached();
}

bool checkValidation(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    for (const char* id : {static_cast<const char*>(nullptr), ""}) {
        if (!rejects([&] { return sdk.get_address_book_contact_v5(id); }, CRoute4Me::ERR_PARAM) ||
            !rejects([&] { return sdk.update_address_book_contact_v5(id, object); }, CRoute4Me::ERR_PARAM))
            return false;
    }
    for (const auto& invalid : {Json::Value(), Json::Value("text"), Json::Value(Json::arrayValue)}) {
        if (!rejects([&] { return sdk.update_address_book_contact_v5("42", invalid); }, CRoute4Me::ERR_PARAM_TP) ||
            !rejects([&] { return sdk.remove_address_book_contacts_by_areas_v5(invalid); }, CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    for (const auto& invalid : {Json::Value(), object, Json::Value("42")}) {
        if (!rejects([&] { return sdk.get_address_book_contacts_by_ids_v5(invalid); }, CRoute4Me::ERR_PARAM_TP) ||
            !rejects([&] { return sdk.remove_address_book_contacts_by_ids_v5(invalid); }, CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    for (const auto& value : {Json::Value(), Json::Value(true), Json::Value("42"), Json::Value(1.5), object}) {
        Json::Value invalid(Json::arrayValue);
        invalid.append(value);
        if (!rejects([&] { return sdk.get_address_book_contacts_by_ids_v5(invalid); }, CRoute4Me::ERR_PARAM_TP) ||
            !rejects([&] { return sdk.remove_address_book_contacts_by_ids_v5(invalid); }, CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    const Json::Value empty(Json::arrayValue);
    if (!rejects([&] { return sdk.get_address_book_contacts_by_ids_v5(empty); }, CRoute4Me::ERR_PARAM) ||
        !rejects([&] { return sdk.remove_address_book_contacts_by_ids_v5(empty); }, CRoute4Me::ERR_PARAM))
        return false;
    rejectEscape = true;
    const bool escaped = rejects([&] { return sdk.update_address_book_contact_v5("escape-failure", object); }, CRoute4Me::ERR_CURL);
    rejectEscape = false;
    return escaped && sdk.get_address_book_contact_v5("42") == 0;
}

Json::Value page()
{
    Json::Value filters(Json::objectValue);
    filters["offset"] = 20;
    filters["limit"] = 2;
    filters["query"] = "Depot";
    return filters;
}

bool checkSearch(CRoute4Me& sdk)
{
    Json::Value filters = page();
    filters["api_key"] = "ignored";
    filters["query"] = "Depot + &?#";
    filters["fields"] = "address_id,address_alias";
    filters["display"] = "unrouted";
    const auto original = filters;
    respond({{"{\"results\":[]}"}});
    if (sdk.search_address_book_contacts_v5(filters) != 0 || filters != original ||
        !matches("GET", "/index/all", Json::Value(),
            "api_key=key%26value&display=unrouted&fields=address_id%2Caddress_alias&limit=2&offset=20&query=Depot%20%2B%20%26%3F%23") ||
        jobHeaderCapture != std::vector<bool>{false} || sdk.get_json_resp().isMember("jobId"))
        return false;
    filters = page();
    filters["offset"] = Json::UInt64(18446744073709551615ULL);
    filters["limit"] = Json::Int64(5000000000LL);
    const auto wide = filters;
    respond({{"{\"results\":[]}"}});
    if (sdk.search_address_book_contacts_v5(filters) != 0 || filters != wide ||
        !matches("GET", "/index/all", Json::Value(),
            "api_key=key%26value&limit=5000000000&offset=18446744073709551615&query=Depot"))
        return false;
    filters = page();
    filters["extension"] = 1e31;
    const auto numeric = filters;
    respond({{"{\"results\":[]}"}});
    if (sdk.search_address_book_contacts_v5(filters) != 0 || filters != numeric ||
        capturedRequest.url.find("%2B") == std::string::npos || capturedRequest.url.find('+') != std::string::npos)
        return false;
    for (const auto& invalid : {Json::Value(), Json::Value("text"), Json::Value(Json::arrayValue)}) {
        respond({});
        if (sdk.search_address_book_contacts_v5(invalid) != CRoute4Me::ERR_SYNTAX || !requests.empty())
            return false;
    }
    for (const char* field : {"offset", "limit"}) {
        filters = page();
        filters.removeMember(field);
        respond({});
        if (sdk.search_address_book_contacts_v5(filters) != CRoute4Me::ERR_PARAM || !requests.empty())
            return false;
        for (const auto& value : {Json::Value(), Json::Value(-1), Json::Value(true), Json::Value(1.5), Json::Value("2")}) {
            filters = page();
            filters[field] = value;
            respond({});
            if (sdk.search_address_book_contacts_v5(filters) != CRoute4Me::ERR_PARAM_TP || !requests.empty())
                return false;
        }
    }
    filters = page();
    filters["limit"] = 0;
    respond({});
    if (sdk.search_address_book_contacts_v5(filters) != CRoute4Me::ERR_PARAM_TP || !requests.empty())
        return false;
    for (const char* field : {"query", "fields", "display", "extension"}) {
        filters = page();
        filters[field] = Json::Value(Json::arrayValue);
        respond({});
        if (sdk.search_address_book_contacts_v5(filters) != CRoute4Me::ERR_PARAM_TP || !requests.empty())
            return false;
    }
    return detached() && !unexpectedRequest;
}

bool checkDepotAndJobReads(CRoute4Me& sdk)
{
    respond({{R"({"status":"processing","code":200})", 200, CURLE_OK,
              {"HTTP/2 200\r\n", "X-R4M-Async-Job-Running-Time: 17\r\n"}}});
    if (sdk.get_address_book_job_status_v5("job /42?") != 0 ||
        !matches("GET", "/job-tracker/status/job%20%2F42%3F") || requests.size() != 1 ||
        sdk.get_json_resp()["status"] != 200 || sdk.get_json_resp()["runningTime"] != "17" ||
        sdk.get_json_resp()["data"]["status"] != "processing")
        return false;

    for (const std::string state : {"processed", "failed"}) {
        const std::string finalBody = "{\"status\":\"" + state + "\",\"code\":303}";
        respond({{finalBody, 303, CURLE_OK, {"HTTP/1.1 100 Continue\r\n", "X-R4M-Async-Job-Running-Time: 999\r\n",
                                            "HTTP/2 303\r\n", "Location: https://result.invalid/job/42\r\n"}}});
        if (sdk.get_address_book_job_status_v5("42") != 0 || !matches("GET", "/job-tracker/status/42") ||
            requests.size() != 1 || sdk.get_json_resp()["status"] != 303 || sdk.get_json_resp()["runningTime"] != "" ||
            sdk.get_json_resp()["location"] != "https://result.invalid/job/42" ||
            sdk.get_json_resp()["data"]["status"] != state || sdk.get_raw_resp() != finalBody)
            return false;
    }

    respond({{"", 303, CURLE_OK, {"Location: /job-result/42\r\n"}}});
    if (sdk.get_address_book_job_status_v5("42") != 0 || requests.size() != 1 ||
        sdk.get_json_resp()["location"] != "/job-result/42" || !sdk.get_json_resp()["data"].isNull())
        return false;

    respond({{"{}", 302}, {"{}", 303}});
    if (sdk.get_address_book_job_status_v5("42") != CRoute4Me::ERR_HTTP ||
        sdk.get_address_book_job_result_v5("42") != CRoute4Me::ERR_HTTP || requests.size() != 2)
        return false;

    respond({{R"({"status":true,"processed":4})"}});
    if (sdk.get_address_book_job_result_v5("..") != 0 || !matches("GET", "/job-tracker/result/%2E%2E") ||
        sdk.get_json_resp()["status"] != 200 || sdk.get_json_resp()["jobId"] != "" ||
        sdk.get_json_resp()["data"]["processed"] != 4 || sdk.get_json_resp().isMember("runningTime") ||
        requests.size() != 1)
        return false;

    respond({{R"({"message":"unknown job"})", 404}});
    if (sdk.get_address_book_job_result_v5("missing") != CRoute4Me::ERR_HTTP || !sdk.get_json_resp().isNull() ||
        sdk.get_raw_resp() != R"({"message":"unknown job"})" || requests.size() != 1)
        return false;

    respond({});
    rejectEscape = true;
    if (sdk.get_address_book_job_result_v5(nullptr) != CRoute4Me::ERR_PARAM ||
        sdk.get_address_book_job_status_v5("") != CRoute4Me::ERR_PARAM ||
        sdk.get_address_book_job_status_v5("escape-failure") != CRoute4Me::ERR_CURL || !requests.empty())
        return false;

    respond({{R"([{"address_id":42,"is_depot":true}])"}});
    if (sdk.get_address_book_depots_v5() != 0 || !matches("GET", "/depots") ||
        !sdk.get_json_resp().isArray() || sdk.get_json_resp().size() != 1 ||
        sdk.get_json_resp()[0]["address_id"] != 42 || jobHeaderCapture != std::vector<bool>{false})
        return false;

    respond({{"invalid JSON"}});
    return sdk.get_address_book_depots_v5() == CRoute4Me::ERR_JSON && sdk.get_json_resp().isNull() &&
           requests.size() == 1 && detached();
}

bool checkGroupFilter(CRoute4Me& sdk)
{
    Json::Value selection(Json::objectValue);
    selection["rules"]["condition"] = "AND";
    selection["rules"]["valid"] = true;
    auto& rule = selection["rules"]["rules"][0];
    rule["id"] = "address_1";
    rule["field"] = "address_1";
    rule["type"] = "string";
    rule["input"] = "text";
    rule["operator"] = "contains";
    rule["value"] = "Louisville";
    selection["fields"].append("address_id");
    selection["order_by"][0].append("address_id");
    selection["order_by"][0].append("desc");
    selection["bounding_box"] = Json::Value();
    const auto original = selection;
    respond({{R"({"results":[{"address_id":12}],"total":1,"fields":["address_id"]})"}});
    if (sdk.filter_address_book_groups_v5(selection, "unrouted") != 0 || selection != original ||
        !matches("POST", "/filter/all", original, "api_key=key%26value&display=unrouted",
                 "https://wh.route4me.com/modules/api/v5.0/address-book/groups") ||
        sdk.get_json_resp()["results"][0]["address_id"] != 12 || requests.size() != 1)
        return false;
    respond({{R"({"results":[],"total":0,"fields":["address_id"]})"}});
    if (sdk.filter_address_book_groups_v5(selection) != 0 ||
        !matches("POST", "/filter/all", original, "api_key=key%26value",
                 "https://wh.route4me.com/modules/api/v5.0/address-book/groups"))
        return false;
    respond({});
    if (sdk.filter_address_book_groups_v5(Json::Value(Json::arrayValue)) != CRoute4Me::ERR_SYNTAX ||
        sdk.filter_address_book_groups_v5(Json::Value(Json::objectValue)) != CRoute4Me::ERR_PARAM_TP || !requests.empty())
        return false;
    respond({{"{}", 406}, {"invalid"}, {"[]"}});
    return sdk.filter_address_book_groups_v5(selection) == CRoute4Me::ERR_HTTP && sdk.get_json_resp().isNull() &&
           sdk.filter_address_book_groups_v5(selection) == CRoute4Me::ERR_JSON &&
           sdk.get_address_book_depots_v5() == 0 && matches("GET", "/depots") && requests.size() == 3;
}

bool checkIndexReads(CRoute4Me& sdk)
{
    Json::Value options(Json::objectValue);
    options["fields"].append("address_alias");
    options["filter"]["selected_areas"].append("north");
    options["filter"]["active"] = false;
    options["order_by"]["extension"] = Json::Value();
    options["wide"] = Json::UInt64(18446744073709551615ULL);
    const auto original = options;
    using Read = int (CRoute4Me::*)(const Json::Value&);
    const std::pair<Read, const char*> payloads[] = {
        {&CRoute4Me::search_address_book_contacts_by_payload_v5, "/index/all"},
        {&CRoute4Me::get_address_book_page_by_payload_v5, "/index/pagination"},
        {&CRoute4Me::get_address_book_clusters_by_payload_v5, "/index/clustering"}
    };
    for (const auto& [read, path] : payloads) {
        respond({{R"({"data":[{"address_id":77}]})"}});
        if ((sdk.*read)(options) != 0 || !matches("POST", path, original) || options != original ||
            sdk.get_json_resp()["data"][0]["address_id"] != 77 || requests.size() != 1)
            return false;
        respond({});
        if ((sdk.*read)(Json::Value(Json::arrayValue)) != CRoute4Me::ERR_SYNTAX || !requests.empty())
            return false;
    }
    Json::Value query(Json::objectValue);
    query["page"] = 2;
    query["per_page"] = Json::UInt64(5000000000ULL);
    query["fields"] = "address_id,address_alias";
    query["api_key"] = "ignored";
    const auto originalQuery = query;
    respond({{R"({"current_page":2,"data":[]})"}});
    if (sdk.get_address_book_page_v5(query) != 0 || query != originalQuery ||
        !matches("GET", "/index/pagination", Json::Value(),
                 "api_key=key%26value&fields=address_id%2Caddress_alias&page=2&per_page=5000000000") ||
        sdk.get_json_resp()["current_page"] != 2 || requests.size() != 1)
        return false;
    respond({});
    query["page"] = 0;
    if (sdk.get_address_book_page_v5(query) != CRoute4Me::ERR_PARAM_TP || !requests.empty())
        return false;
    query = Json::Value(Json::objectValue);
    query["query"] = "Main & 1st";
    query["display"] = "routed";
    respond({{"[]"}});
    if (sdk.get_address_book_clusters_v5(query) != 0 ||
        !matches("GET", "/index/clustering", Json::Value(), "api_key=key%26value&display=routed&query=Main%20%26%201st") ||
        !sdk.get_json_resp().isArray() || requests.size() != 1)
        return false;
    respond({{"{}", 406}, {"invalid"}, {R"({"fields":["zone"]})"}});
    return sdk.get_address_book_clusters_by_payload_v5(options) == CRoute4Me::ERR_HTTP &&
           sdk.get_json_resp().isNull() && sdk.get_address_book_page_v5(Json::Value(Json::objectValue)) == CRoute4Me::ERR_JSON &&
           sdk.get_address_book_custom_fields_v5() == 0 && matches("GET", "/custom-fields") &&
           sdk.get_json_resp()["fields"][0] == "zone" && requests.size() == 3 && detached();
}

bool checkBatchWrites(CRoute4Me& sdk)
{
    Json::Value contact(Json::objectValue);
    contact["address_1"] = "10 Main St";
    contact["eligible_depot"] = false;
    contact["custom_fields"]["desk"] = Json::Value();
    Json::Value contacts(Json::arrayValue);
    contacts.append(contact);
    contact["address_1"] = "20 Main St";
    contacts.append(contact);
    Json::Value expectedCreate(Json::objectValue);
    expectedCreate["data"] = contacts;
    const std::string success = R"({"results":[{"address_id":12},{"address_id":13}]})";
    respond({{success}});
    if (sdk.create_address_book_contacts_v5(contacts) != 0 || !matches("POST", "/batch-create", expectedCreate) ||
        contacts != expectedCreate["data"] || sdk.get_json_resp()["results"][1]["address_id"] != 13 ||
        requests.size() != 1)
        return false;

    auto selected = ids();
    selected.append(selected[0].asInt64());
    Json::Value changes = contact;
    changes["address_ids"].append(99);
    changes["service_time"] = 0;
    const auto original = changes;
    Json::Value expectedUpdate = changes;
    expectedUpdate["address_ids"] = selected;
    respond({{success}});
    if (sdk.update_address_book_contacts_by_ids_v5(selected, changes) != 0 ||
        !matches("PUT", "/batch-update", expectedUpdate) || changes != original ||
        selected != expectedUpdate["address_ids"] || sdk.get_json_resp()["results"].size() != 2 ||
        requests.size() != 1)
        return false;

    Json::Value filter(Json::objectValue);
    filter["query"] = "Depot";
    filter["bounding_box"] = Json::Value();
    Json::Value area(Json::objectValue);
    area["filter"] = filter;
    area["data"] = contact;
    respond({{"", 202, CURLE_OK, {"HTTP/2 202\r\n", "Location: /job/status/42\r\n", "X-Job-Id: 42\r\n"}}});
    if (sdk.update_address_book_contacts_by_areas_v5(filter, contact) != 0 ||
        !matches("PUT", "/update-by-areas", area) || filter != area["filter"] || contact != area["data"] ||
        sdk.get_json_resp()["status"] != 202 || sdk.get_json_resp()["jobId"] != "42" ||
        sdk.get_json_resp()["location"] != "/job/status/42" || !sdk.get_json_resp()["data"].isNull() ||
        requests.size() != 1)
        return false;

    Json::Value invalidContacts = contacts;
    invalidContacts.append(7);
    Json::Value invalidIds = selected;
    invalidIds.append(false);
    respond({});
    if (sdk.create_address_book_contacts_v5(contact) != CRoute4Me::ERR_PARAM_TP ||
        sdk.create_address_book_contacts_v5(Json::Value(Json::arrayValue)) != CRoute4Me::ERR_PARAM ||
        sdk.create_address_book_contacts_v5(invalidContacts) != CRoute4Me::ERR_PARAM_TP ||
        sdk.update_address_book_contacts_by_ids_v5(invalidIds, changes) != CRoute4Me::ERR_PARAM_TP ||
        sdk.update_address_book_contacts_by_ids_v5(selected, contacts) != CRoute4Me::ERR_PARAM_TP ||
        sdk.update_address_book_contacts_by_areas_v5(Json::Value(Json::objectValue), contact) != CRoute4Me::ERR_PARAM ||
        sdk.update_address_book_contacts_by_areas_v5(contacts, contact) != CRoute4Me::ERR_PARAM_TP ||
        sdk.update_address_book_contacts_by_areas_v5(filter, contacts) != CRoute4Me::ERR_PARAM_TP || !requests.empty())
        return false;

    respond({{R"({"message":"invalid contact"})", 406}, {"invalid JSON"}, {success}});
    return sdk.update_address_book_contacts_by_areas_v5(filter, contact) == CRoute4Me::ERR_HTTP &&
           sdk.get_json_resp().isNull() && sdk.get_raw_resp() == R"({"message":"invalid contact"})" &&
           sdk.update_address_book_contacts_by_ids_v5(selected, changes) == CRoute4Me::ERR_JSON &&
           sdk.create_address_book_contacts_v5(contacts) == 0 && sdk.get_json_resp()["results"].size() == 2 &&
           jobHeaderCapture == std::vector<bool>({true, false, false}) && requests.size() == 3 && detached();
}

bool checkChunkedRemoval(CRoute4Me& sdk)
{
    auto selected = ids();
    selected.append(selected[0]);
    const auto original = selected;
    std::vector<Json::ArrayIndex> offsets, counts;
    std::vector<std::string> jobs;
    auto record = [&](Json::ArrayIndex offset, Json::ArrayIndex count, const Json::Value& receipt) {
        offsets.push_back(offset);
        counts.push_back(count);
        jobs.push_back(receipt["jobId"].asString());
    };
    const Reply first{"", 202, CURLE_OK, {"X-Job-Id: first\r\n"}};
    const Reply second{"", 202, CURLE_OK, {"X-Job-Id: second\r\n"}};
    respond({first, second});
    if (address_book_example::remove_id_chunks(sdk, selected, 2, record) != 0 || selected != original ||
        offsets != std::vector<Json::ArrayIndex>({0, 2}) || counts != std::vector<Json::ArrayIndex>({2, 1}) ||
        jobs != std::vector<std::string>({"first", "second"}) || requests.size() != 2 || unexpectedRequest)
        return false;
    for (size_t i = 0; i < requests.size(); ++i) {
        const auto& request = requests[i];
        std::istringstream input(request.payload);
        Json::Value body;
        std::string errors;
        Json::Value expected(Json::objectValue);
        expected["address_ids"].append(original[offsets[i]]);
        if (i == 0)
            expected["address_ids"].append(original[1]);
        if (request.method != "DELETE" || request.url != endpoint + "/delete?api_key=key%26value" ||
            !Json::parseFromStream(Json::CharReaderBuilder(), input, &body, &errors) || body != expected)
            return false;
    }
    offsets.clear();
    counts.clear();
    jobs.clear();
    respond({first, {"{}", 503}});
    if (address_book_example::remove_id_chunks(sdk, selected, 1, record) != CRoute4Me::ERR_HTTP ||
        offsets != std::vector<Json::ArrayIndex>{0} || counts != std::vector<Json::ArrayIndex>{1} ||
        jobs != std::vector<std::string>{"first"} || requests.size() != 2 || unexpectedRequest || !detached())
        return false;

    respond({});
    selected.append("invalid");
    const Json::Value empty(Json::arrayValue);
    return address_book_example::remove_id_chunks(sdk, selected, 2, record) == CRoute4Me::ERR_PARAM_TP &&
           address_book_example::remove_id_chunks(sdk, original, 0, record) == CRoute4Me::ERR_PARAM &&
           address_book_example::remove_id_chunks(sdk, empty, 2, record) == 0 &&
           requests.empty() && !unexpectedRequest && jobs.size() == 1;
}

bool checkSearchedRemoval(CRoute4Me& sdk)
{
    const auto filters = page();
    const std::string selected = "{\"results\":[{\"address_id\":5000000000},{\"address_id\":18446744073709551615}],\"total\":9000}";
    Json::ArrayIndex count = 0;
    respond({{selected}, {"", 202, CURLE_OK, {"HTTP/2 202\r\n", "X-Job-Id: selected-page\r\n"}}});
    Json::Value expected(Json::objectValue);
    expected["address_ids"] = ids();
    if (address_book_example::remove_searched_page(sdk, filters, count) != 0 || count != 2 ||
        requests.size() != 2 || !replies.empty() || unexpectedRequest ||
        requests[0].method != "GET" || !requests[0].payload.empty() ||
        requests[0].url != endpoint + "/index/all?api_key=key%26value&limit=2&offset=20&query=Depot" ||
        !matches("DELETE", "/delete", expected) ||
        jobHeaderCapture != std::vector<bool>({false, true}) || sdk.get_json_resp()["status"] != 202 ||
        sdk.get_json_resp()["jobId"] != "selected-page")
        return false;
    // A nonzero total does not cause another page to be fetched.
    respond({{"{\"results\":[],\"total\":9000}"}});
    if (address_book_example::remove_searched_page(sdk, filters, count) != 0 || count != 0 ||
        requests.size() != 1 || !replies.empty() || unexpectedRequest || !detached())
        return false;
    for (const char* invalid : {
            "{}", "null", "[]", "{\"results\":null}", "{\"results\":{}}",
            "{\"results\":[42]}", "{\"results\":[{\"address_id\":1},{}]}",
            "{\"results\":[{\"address_id\":1},{\"address_id\":null}]}",
            "{\"results\":[{\"address_id\":1},{\"address_id\":\"2\"}]}",
            "{\"results\":[{\"address_id\":1},{\"address_id\":true}]}",
            "{\"results\":[{\"address_id\":1},{\"address_id\":2.5}]}",
            "{\"results\":[{\"address_id\":1},{\"address_id\":0}]}",
            "{\"results\":[{\"address_id\":1},{\"address_id\":-2}]}",
            "{\"results\":[{\"address_id\":1},{\"address_id\":1}]}",
            "{\"results\":[{\"address_id\":1},{\"address_id\":2},{\"address_id\":3}]}"}) {
        respond({{invalid}});
        if (address_book_example::remove_searched_page(sdk, filters, count) != CRoute4Me::ERR_JSON ||
            count != 0 || requests.size() != 1 || unexpectedRequest || !detached())
            return false;
    }
    for (const auto& failure : {Reply{selected, 403}, Reply{selected, 500},
                                Reply{"invalid JSON"}, Reply{"{\"results\":[]} trailing"},
                                Reply{"{\"results\":[],\"results\":[{\"address_id\":1}]}"},
                                Reply{"{\"results\":[{\"address_id\":1,\"address_id\":2}]}"},
                                Reply{"{\"results\":[{\"address_id\":1}],}"},
                                Reply{"{/* comment */\"results\":[{\"address_id\":1}]}"},
                                Reply{""}, Reply{"", 202},
                                Reply{"{\"errors\":[\"rejected\"],\"results\":[{\"address_id\":1}]}"},
                                Reply{selected, 200, CURLE_COULDNT_CONNECT}}) {
        respond({failure});
        const int result = address_book_example::remove_searched_page(sdk, filters, count);
        const int expectedError = failure.transfer != CURLE_OK ? CRoute4Me::ERR_CURL_RESP :
            failure.status >= 400 ? CRoute4Me::ERR_HTTP : failure.body.empty() ? CRoute4Me::ERR_CURL_EMPTY :
            failure.body.starts_with("{\"errors\"") ? CRoute4Me::ERR_API : CRoute4Me::ERR_JSON;
        if (result != expectedError || sdk.get_err_code() != expectedError || count != 0 ||
            requests.size() != 1 || unexpectedRequest || !detached() ||
            jobHeaderCapture != std::vector<bool>{false})
            return false;
    }
    respond({{selected}});
    failInfo = true;
    const int infoError = address_book_example::remove_searched_page(sdk, filters, count);
    failInfo = false;
    if (infoError != CRoute4Me::ERR_CURL_RESP || count != 0 || requests.size() != 1 || !detached())
        return false;
    respond({{selected}, {"{\"message\":\"rejected\"}", 500}});
    if (address_book_example::remove_searched_page(sdk, filters, count) != CRoute4Me::ERR_HTTP ||
        count != 2 || requests.size() != 2 || !replies.empty() || unexpectedRequest || !detached())
        return false;
    respond({{selected}, {"", 202}});
    return address_book_example::remove_searched_page(sdk, filters, count) == 0 && count == 2 &&
        requests.size() == 2 && replies.empty() && !unexpectedRequest && detached();
}
} // namespace

extern "C" void __real_curl_easy_reset(CURL*);
extern "C" void __wrap_curl_easy_reset(CURL* handle)
{
    pending = {};
    customMethod.clear();
    bodyCallback = headerCallback = nullptr;
    bodyContext = headerContext = nullptr;
    __real_curl_easy_reset(handle);
}

extern "C" CURLcode __wrap_curl_easy_setopt(CURL*, CURLoption option, ...)
{
    if (failHeader && option == CURLOPT_HEADERDATA)
        return CURLE_BAD_FUNCTION_ARGUMENT;
    va_list args;
    va_start(args, option);
    if (option == CURLOPT_URL)
        pending.url = va_arg(args, const char*);
    else if (option == CURLOPT_CUSTOMREQUEST)
        customMethod = va_arg(args, const char*);
    else if (option == CURLOPT_HTTPGET && va_arg(args, long))
        pending.method = "GET";
    else if (option == CURLOPT_POSTFIELDS) {
        pending.payload = va_arg(args, const char*);
        pending.method = "POST";
    } else if (option == CURLOPT_WRITEFUNCTION)
        bodyCallback = va_arg(args, curl_write_callback);
    else if (option == CURLOPT_WRITEDATA)
        bodyContext = va_arg(args, void*);
    else if (option == CURLOPT_HEADERFUNCTION)
        headerCallback = va_arg(args, curl_write_callback);
    else if (option == CURLOPT_HEADERDATA)
        headerContext = va_arg(args, void*);
    else if (option == CURLOPT_HTTPHEADER) {
        for (auto* h = va_arg(args, curl_slist*); h; h = h->next)
            pending.headers.emplace_back(h->data);
    }
    va_end(args);
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_perform(CURL*)
{
    capturedRequest = pending;
    if (!customMethod.empty())
        capturedRequest.method = customMethod;
    requests.push_back(capturedRequest);
    jobHeaderCapture.push_back(headerCallback != nullptr);
    if (sequence) {
        if (replies.empty()) {
            unexpectedRequest = true;
            return CURLE_ABORTED_BY_CALLBACK;
        }
        auto reply = std::move(replies.front());
        replies.pop_front();
        responseBody = std::move(reply.body);
        responseStatus = reply.status;
        transferResult = reply.transfer;
        responseHeaders = std::move(reply.headers);
    }
    if (transferResult != CURLE_OK)
        return transferResult;
    for (auto line : responseHeaders) {
        if (headerCallback && headerCallback(line.data(), 1, line.size(), headerContext) != line.size())
            return CURLE_WRITE_ERROR;
    }
    if (!responseBody.empty() && bodyCallback &&
        bodyCallback(responseBody.data(), 1, responseBody.size(), bodyContext) != responseBody.size())
        return CURLE_WRITE_ERROR;
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_getinfo(CURL*, CURLINFO option, ...)
{
    if (failInfo)
        return CURLE_BAD_FUNCTION_ARGUMENT;
    va_list args;
    va_start(args, option);
    if (option == CURLINFO_RESPONSE_CODE)
        *va_arg(args, long*) = responseStatus;
    va_end(args);
    return CURLE_OK;
}

extern "C" char* __real_curl_easy_escape(CURL*, const char*, int);
extern "C" char* __wrap_curl_easy_escape(CURL* handle, const char* text, int length)
{
    const size_t size = length == 0 ? std::strlen(text) : static_cast<size_t>(length);
    if (rejectEscape && std::string_view(text, size) == "escape-failure")
        return nullptr;
    return __real_curl_easy_escape(handle, text, length);
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = checkRequests(sdk) && checkJobs(sdk) && checkErrors(sdk) && checkValidation(sdk) &&
                 checkSearch(sdk) && checkSearchedRemoval(sdk) && checkDepotAndJobReads(sdk) && checkBatchWrites(sdk) &&
                 checkIndexReads(sdk) && checkGroupFilter(sdk) && checkChunkedRemoval(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "V5 address-book request, job response or isolation check failed\n";
    return passed ? 0 : 1;
}
