#include "SimulatedCurl.h"
#include <route4me.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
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
};
Counts* observing = nullptr;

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
    static const std::vector<std::string> jsonHeaders{"Content-Type: application/json", "Accept: application/json"};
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
#else
        std::cout << ",\"mode\":\"thread_cpu\"";
        printQuartiles(row.toTransfer.empty() ? "lifecycle_cpu" : "mock_end_to_end_cpu", row.total);
        printQuartiles("through_request_capture_cpu", row.toTransfer);
#endif
        std::cout << "}\n";
    }
}
}

#ifdef ROUTE4ME_MEASURE_CURL_COUNTS
// Forward calls to libcurl; measure the SDK's direct setup and teardown calls.
extern "C" {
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

int main()
{
    CRoute4Me::init();
    const bool ok = run();
    CRoute4Me::cleanup();
    if (!ok) {
        std::cerr << "Unexpected offline request, response or recovery\n";
        return 1;
    }
    printRows();
}
