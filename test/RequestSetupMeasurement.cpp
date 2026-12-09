#include "SimulatedCurl.h"
#include <route4me.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <time.h>
#include <utility>
#include <vector>

namespace {
using namespace simulated_curl;

#ifdef ROUTE4ME_MEASURE_CURL_COUNTS
struct Counts {
    unsigned handle_init{}, handle_cleanup{}, header_append{}, header_free{};
    unsigned form_init{}, form_part{}, form_data{}, form_free{}, transfers{}, json_bodies{};
    std::size_t json_bytes{};
#ifdef ROUTE4ME_COUNT_DIRECT_NEW
    std::uint64_t direct_new_calls{}, direct_new_bytes{};
#endif
};
Counts* observing = nullptr;

#ifdef ROUTE4ME_COUNT_DIRECT_NEW
void* recordAllocation(void* memory, std::size_t bytes)
{
    if (observing) {
        ++observing->direct_new_calls;
        observing->direct_new_bytes += bytes;
    }
    return memory;
}
#endif

void atTransfer(const CapturedRequest& request)
{
    if (!observing) return;
    ++observing->transfers;
    if (!request.payload.empty()) {
        ++observing->json_bodies;
        observing->json_bytes += request.payload.size();
    }
}
#else
std::int64_t cpuNs()
{
    timespec now{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &now) != 0)
        throw std::runtime_error("thread CPU clock unavailable");
    return static_cast<std::int64_t>(now.tv_sec) * 1000000000 + now.tv_nsec;
}

std::int64_t transferStart{};
// SimulatedCurl has captured the request here and has yet to deliver the reply.
void atTransfer(const CapturedRequest&) { transferStart = cpuNs(); }
#endif

struct Row {
    unsigned samples{};
#ifdef ROUTE4ME_MEASURE_CURL_COUNTS
    Counts counts;
#else
    std::vector<std::int64_t> total, toTransfer;
#endif
};
std::map<std::pair<std::string, std::string>, Row> rows;

template<class Operation>
int measure(Row& row, Operation operation)
{
#ifdef ROUTE4ME_MEASURE_CURL_COUNTS
    observing = &row.counts;
    const int result = operation();
    observing = nullptr;
#else
    transferStart = 0;
    const auto start = cpuNs();
    const int result = operation();
    const auto end = cpuNs();
    row.total.push_back(end - start);
    if (transferStart) row.toTransfer.push_back(transferStart - start);
#endif
    ++row.samples;
    return result;
}

enum class Kind { read, json, form };
const std::vector<std::string> jsonHeaders{"Content-Type: application/json", "Accept: application/json"};
struct Workload {
    const char* name;
    Kind kind;
    std::string url;
    Json::Value body;
    std::string expectedPayload;
};

bool request(CRoute4Me& sdk, const Workload& task, const char* phase, bool fail = false)
{
    Row& row = rows[{phase, task.name}];
    const auto before = transfers;
    transferResult = fail ? CURLE_RECV_ERROR : CURLE_OK;
    const int result = measure(row, [&]() {
        if (task.kind == Kind::read) return sdk.get_vehicle_v5("test /");
        if (task.kind == Kind::form) return sdk.move_route_destination("route", "123");
        return sdk.create_vehicle_v5(task.body);
    });
    transferResult = CURLE_OK;
    static const std::vector<std::string> formHeaders{"Accept: application/json"};
    if (transfers != before + 1 || !detached() || captured.url != task.url ||
        captured.method != (task.kind == Kind::read ? "GET" : "POST") || captured.payload != task.expectedPayload ||
        usedMime != (task.kind == Kind::form) || captured.headers != (usedMime ? formHeaders : jsonHeaders))
    {
        std::cerr << phase << ' ' << task.name << ": unexpected captured request\n";
        return false;
    }
    const bool expected = fail ? result == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull()
                               : result == 0 && sdk.get_raw_resp() == response && sdk.get_json_resp()["success"] == true;
    if (!expected)
        std::cerr << phase << ' ' << task.name << ": unexpected response, SDK result " << result << '\n';
    return expected;
}

struct PageCase {
    const char* name;
    Json::Value options;
    std::string url;
    int result{};
    const char* error{};
};

PageCase sortedPage(const char* name, unsigned pairs)
{
    PageCase task{name, Json::Value(Json::objectValue),
                  "https://wh.route4me.com/modules/api/v5.0/vehicles/paginate?api_key=fixture%26key"};
    auto& order = task.options["order_by"];
    order = Json::Value(Json::arrayValue);
    std::map<std::string, std::string> terms;
    for (unsigned i = 0; i < pairs; ++i) {
        const std::string index = std::to_string(i);
        auto& pair = order[i];
        pair.append("fleet /" + index);
        pair.append("asc");
        const std::string prefix = "&order_by%5B" + index + "%5D%5B";
        // The wire order follows the original keys, before URL encoding.
        terms["order_by[" + index + "]"] = prefix + "0%5D=fleet%20%2F" + index + prefix + "1%5D=asc";
    }
    for (const auto& term : terms) task.url += term.second;
    return task;
}

bool pageTransfer(const PageCase& task, bool verbose)
{
    return captured.method == "GET" && captured.url == task.url && captured.payload.empty() &&
           captured.headers == jsonHeaders && usedVerbose == verbose && !usedMime && !usedHeaderCallback;
}

bool measurePage(CRoute4Me& sdk, const PageCase& task, const PageCase& empty, bool verbose)
{
    const std::string seed = R"({"page":1})";
    response = seed;
    if (sdk.get_vehicles_paginated_v5(empty.options) != 0 || !pageTransfer(empty, verbose) ||
        sdk.get_raw_resp() != seed || sdk.get_json_resp()["page"] != 1) return false;
    Json::Value options(task.options);
    response = R"({"page":2})";
    const auto before = transfers;
    Row& row = rows[{verbose ? "validation_verbose" : "validation_quiet", task.name}];
    const int result = measure(row, [&] { return sdk.get_vehicles_paginated_v5(options); });
    if (result != task.result || sdk.get_err_code() != result || options != task.options || !detached()) return false;
    if (result != 0) {
        // Local validation returns before transfer setup. The prior reply is still observable.
        if (transfers != before || sdk.get_err_msg() != task.error ||
            sdk.get_raw_resp() != seed || sdk.get_json_resp()["page"] != 1) return false;
        if (sdk.get_vehicles_paginated_v5(empty.options) != 0 || sdk.get_err_code() != 0 ||
            !pageTransfer(empty, verbose)) return false;
    } else if (!pageTransfer(task, verbose)) {
        return false;
    }
    return transfers == before + 1 && sdk.get_raw_resp() == response &&
           sdk.get_json_resp()["page"] == 2 && detached();
}

bool validationCases()
{
    const auto empty = sortedPage("sort_empty_0", 0);
    const auto large = sortedPage("sort_large_64", 64);
    auto invalidSort = [&](const char* name, Json::ArrayIndex index) {
        PageCase task{name, large.options, {}, CRoute4Me::ERR_PARAM,
                      "expect order_by pairs of field and asc/desc direction"};
        task.options["order_by"][index][1] = "bad";
        return task;
    };
    Json::Value wrongPage(Json::objectValue);
    wrongPage["page"] = "1";
    auto twoErrors = invalidSort("invalid_sort_and_page", 0);
    twoErrors.options["page"] = "1";
    auto earlierError = invalidSort("invalid_field_before_sort", 63);
    earlierError.options["aaa"] = Json::Value(Json::arrayValue);
    earlierError.result = CRoute4Me::ERR_PARAM_TP;
    earlierError.error = "invalid vehicle page query type: aaa";
    PageCase sparse{"sparse_sort_with_hole", Json::Value(Json::objectValue), {}, CRoute4Me::ERR_PARAM,
                    "expect order_by pairs of field and asc/desc direction"};
    sparse.options["order_by"][1] = large.options["order_by"][0];
    auto wrapped = empty;
    wrapped.name = "sort_wrapped_size_0";
    // JsonCpp stores this as one sparse map entry, not a huge allocation.
    wrapped.options["order_by"][std::numeric_limits<Json::ArrayIndex>::max()] = "not a pair";
    const std::array<PageCase, 11> cases{{
        empty, sortedPage("sort_small_1", 1), large,
        {"null", Json::Value(), {}, CRoute4Me::ERR_SYNTAX, "expect valid json object"},
        {"page_wrong_type", wrongPage, {}, CRoute4Me::ERR_PARAM_TP, "invalid vehicle page query type: page"},
        invalidSort("invalid_first_of_64", 0), invalidSort("invalid_last_of_64", 63), twoErrors, earlierError, sparse, wrapped
    }};
    CRoute4Me quiet("fixture&key"), verbose("fixture&key", true);
    for (unsigned sample = 0; sample < 31; ++sample) {
        for (std::size_t i = 0; i < cases.size(); ++i) {
            const auto& task = cases[(sample + i) % cases.size()];
            for (unsigned turn = 0; turn < 2; ++turn) {
                const bool trace = (sample + i + turn) % 2 != 0;
                if (!measurePage(trace ? verbose : quiet, task, empty, trace)) {
                    std::cerr << "Vehicle pagination check failed for " << task.name << " verbose=" << trace << '\n';
                    return false;
                }
            }
        }
    }
    return true;
}

bool batchOrderScaling()
{
    struct Batch {
        std::string name;
        Json::Value orders{Json::arrayValue};
        Json::Value expectedBody{Json::objectValue};
        std::string payload;
    };
    std::vector<Batch> batches;
    for (unsigned size : {0U, 1U, 16U, 256U}) {
        Batch batch;
        batch.name = "orders_" + std::to_string(size);
        for (unsigned i = 0; i < size; ++i) {
            // Each pair is identical. Alternate sparse and nested objects.
            auto& order = batch.orders[i];
            order["address_alias"] = "Depot / caf\xc3\xa9 " + std::to_string(i / 2);
            if ((i / 2) % 2 == 0) {
                order["is_pending"] = false;
                auto& details = order["extension"];
                details["amount"] = 0;
                details["unset"] = Json::Value();
                details["id"] = Json::UInt64(9007199254740993ULL);
            }
        }
        batch.expectedBody["data"] = batch.orders;
        batch.payload = Json::FastWriter().write(batch.expectedBody);
        batches.push_back(std::move(batch));
    }

    CRoute4Me sdk("fixture&key");
    response = R"({"status":true,"async":true})";
    const std::string url = "https://wh.route4me.com/modules/api/v5.0/orders-platform/batch-create?api_key=fixture%26key";
    for (unsigned sample = 0; sample < 32; ++sample) {
        for (std::size_t offset = 0; offset < batches.size(); ++offset) {
            const auto& batch = batches[(sample + offset) % batches.size()];
            const auto before = transfers;
            auto& row = rows[{"batch_create", batch.name}];
            const int result = measure(row, [&] { return sdk.batch_create_orders_v5(batch.orders); });
            const bool matches = batch.orders.empty()
                ? result == CRoute4Me::ERR_PARAM && transfers == before
                : result == 0 && transfers == before + 1 && captured.method == "POST" &&
                  captured.url == url && captured.headers == jsonHeaders && captured.payload == batch.payload &&
                  !usedMime && !usedHeaderCallback && sdk.get_raw_resp() == response &&
                  sdk.get_json_resp()["status"] == true && sdk.get_json_resp()["async"] == true;
            if (!matches || !detached() || batch.orders != batch.expectedBody["data"]) {
                std::cerr << "Unexpected batch-create result for " << batch.name << '\n';
                return false;
            }
        }
    }
    return true;
}

bool serialClientReuse(const std::string& vehicles)
{
    const std::array<std::string, 2> replies{{
        R"({"success":true,"client":"first"})", R"({"success":true,"client":"other"})"
    }};
    const std::array<Workload, 2> reads{{
        {"read", Kind::read, vehicles + "/test%20%2F?api_key=fixture-a", {}, {}},
        {"read", Kind::read, vehicles + "/test%20%2F?api_key=fixture-b", {}, {}}
    }};
    // Both patterns issue four identical-size GETs to each warmed client.
    const std::array<unsigned, 8> grouped{{0, 0, 0, 0, 1, 1, 1, 1}};
    const std::array<unsigned, 8> alternating{{0, 1, 0, 1, 0, 1, 0, 1}};
    for (unsigned sample = 0; sample < 32; ++sample) {
        CRoute4Me first("fixture-a"), other("fixture-b");
        const std::array<CRoute4Me*, 2> clients{{&first, &other}};
        for (unsigned i = 0; i < clients.size(); ++i) {
            response = replies[i];
            if (!request(*clients[i], reads[i], "two_clients_first")) return false;
        }
        for (unsigned pass = 0; pass < 2; ++pass) {
            const bool alternate = (sample + pass) % 2 != 0;
            const char* phase = alternate ? "two_clients_alternating" : "two_clients_grouped";
            for (unsigned i : alternate ? alternating : grouped) {
                response = replies[i];
                if (!request(*clients[i], reads[i], phase)) return false;
                const auto peer = 1 - i;
                if (clients[peer]->get_raw_resp() != replies[peer] ||
                    clients[peer]->get_json_resp()["client"] != (peer == 0 ? "first" : "other")) {
                    std::cerr << phase << ": request changed the other client's response\n";
                    return false;
                }
            }
        }
    }
    return true;
}

bool run()
{
    const std::string vehicles = "https://wh.route4me.com/modules/api/v5.0/vehicles";
    const std::string key = "?api_key=fixture%26key";
    std::array<Workload, 4> tasks{{
        {"read", Kind::read, vehicles + "/test%20%2F" + key, {}, {}},
        {"json_small", Kind::json, vehicles + key, {}, {}},
        {"json_large", Kind::json, vehicles + key, {}, {}},
        {"multipart", Kind::form, "https://api.route4me.com/actions/route/move_route_destination.php" + key, {}, {}}
    }};
    tasks[1].body["vehicle_alias"] = "test vehicle";
    tasks[2].body = tasks[1].body;
    tasks[2].body["description"] = std::string(16 * 1024, 'x');
    for (auto& task : tasks)
        if (task.kind == Kind::json) task.expectedPayload = Json::FastWriter().write(task.body);
    response = R"({"success":true,"data":{"vehicle_id":"example"}})";
    onRequest = atTransfer;

    for (unsigned sample = 0; sample < 31; ++sample) {
        for (std::size_t index = 0; index < tasks.size(); ++index) {
            const auto first = (sample + index) % tasks.size();
            const auto& task = tasks[first];
            std::optional<CRoute4Me> sdk;
            measure(rows[{"construct", "client"}], [&] { sdk.emplace("fixture&key"); return 0; });
            if (!request(*sdk, task, "first")) return false;
            for (unsigned repeat = 0; repeat < 4; ++repeat)
                if (!request(*sdk, task, "repeated")) return false;
            for (std::size_t next = 1; next <= tasks.size(); ++next) {
                const auto& alternating = tasks[(first + next) % tasks.size()];
                if (!request(*sdk, alternating, "alternating")) return false;
            }
            if (!request(*sdk, task, "failure", true) || !request(*sdk, task, "recovery")) return false;
            measure(rows[{"destroy", "client"}], [&] { sdk.reset(); return 0; });
        }
    }
    return serialClientReuse(vehicles);
}

#ifndef ROUTE4ME_MEASURE_CURL_COUNTS
void printQuartiles(const char* name, std::vector<std::int64_t>& values)
{
    if (values.empty()) return;
    std::sort(values.begin(), values.end());
    const auto last = values.size() - 1;
    std::cout << ",\"" << name << "_ns_p25\":" << values[last / 4]
              << ",\"" << name << "_ns_p50\":" << values[last / 2]
              << ",\"" << name << "_ns_p75\":" << values[3 * last / 4];
}
#endif

void printRows()
{
    for (auto& [key, row] : rows) {
        std::cout << "{\"phase\":\"" << key.first << "\",\"workload\":\"" << key.second
                  << "\",\"samples\":" << row.samples;
#ifdef ROUTE4ME_MEASURE_CURL_COUNTS
        const auto& c = row.counts;
        std::cout << ",\"mode\":\"counts_total\",\"easy_init\":" << c.handle_init
                  << ",\"easy_cleanup\":" << c.handle_cleanup << ",\"slist_append\":" << c.header_append
                  << ",\"slist_free\":" << c.header_free << ",\"mime_init\":" << c.form_init
                  << ",\"mime_addpart\":" << c.form_part << ",\"mime_data\":" << c.form_data
                  << ",\"mime_free\":" << c.form_free << ",\"transfers\":" << c.transfers
                  << ",\"json_body_submissions\":" << c.json_bodies << ",\"json_submitted_bytes\":" << c.json_bytes;
#ifdef ROUTE4ME_COUNT_DIRECT_NEW
        std::cout << ",\"direct_new_calls\":" << c.direct_new_calls
                  << ",\"direct_new_requested_bytes\":" << c.direct_new_bytes;
#endif
#else
        std::cout << ",\"mode\":\"thread_cpu\"";
        const bool lifecycle = key.first == "construct" || key.first == "destroy";
        const char* scope = lifecycle ? "lifecycle_cpu" :
                            row.toTransfer.empty() ? "pre_transfer_rejection_cpu" : "mock_end_to_end_cpu";
        printQuartiles(scope, row.total);
        printQuartiles("through_request_capture_cpu", row.toTransfer);
#endif
        std::cout << "}\n";
    }
}
}

#ifdef ROUTE4ME_MEASURE_CURL_COUNTS
// Forward calls to libcurl; measure the SDK's direct setup and teardown calls.
extern "C" {
#ifdef ROUTE4ME_COUNT_DIRECT_NEW
void* __real__Znwm(std::size_t);
void* __wrap__Znwm(std::size_t bytes) {
    return recordAllocation(__real__Znwm(bytes), bytes);
}
void* __real__Znam(std::size_t);
void* __wrap__Znam(std::size_t bytes) {
    return recordAllocation(__real__Znam(bytes), bytes);
}
#endif
CURL* __real_curl_easy_init();
CURL* __wrap_curl_easy_init() {
    if (observing) ++observing->handle_init;
    return __real_curl_easy_init();
}
void __real_curl_easy_cleanup(CURL*);
void __wrap_curl_easy_cleanup(CURL* handle) {
    if (observing) ++observing->handle_cleanup;
    __real_curl_easy_cleanup(handle);
}
curl_slist* __real_curl_slist_append(curl_slist*, const char*);
curl_slist* __wrap_curl_slist_append(curl_slist* list, const char* value) {
    if (observing) ++observing->header_append;
    return __real_curl_slist_append(list, value);
}
void __real_curl_slist_free_all(curl_slist*);
void __wrap_curl_slist_free_all(curl_slist* list) {
    if (observing) ++observing->header_free;
    __real_curl_slist_free_all(list);
}
curl_mime* __real_curl_mime_init(CURL*);
curl_mime* __wrap_curl_mime_init(CURL* handle) {
    if (observing) ++observing->form_init;
    return __real_curl_mime_init(handle);
}
curl_mimepart* __real_curl_mime_addpart(curl_mime*);
curl_mimepart* __wrap_curl_mime_addpart(curl_mime* form) {
    if (observing) ++observing->form_part;
    return __real_curl_mime_addpart(form);
}
CURLcode __real_curl_mime_data(curl_mimepart*, const char*, size_t);
CURLcode __wrap_curl_mime_data(curl_mimepart* part, const char* data, size_t length) {
    if (observing) ++observing->form_data;
    return __real_curl_mime_data(part, data, length);
}
void __real_curl_mime_free(curl_mime*);
void __wrap_curl_mime_free(curl_mime* form) {
    if (observing) ++observing->form_free;
    __real_curl_mime_free(form);
}
}
#endif

int main(int argc, char** argv)
{
    const bool validationOnly = argc == 2 && std::string(argv[1]) == "--validation-only";
    if (argc != 1 && !validationOnly) {
        std::cerr << "Usage: " << argv[0] << " [--validation-only]\n";
        return 2;
    }
    CRoute4Me::init();
    onRequest = atTransfer;
    const bool ok = validationOnly ? validationCases() : run() && validationCases() && batchOrderScaling();
    CRoute4Me::cleanup();
    if (!ok) {
        std::cerr << "Unexpected offline request, response or recovery\n";
        return 1;
    }
    printRows();
}
