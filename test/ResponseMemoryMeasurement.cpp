#include "SimulatedCurl.h"
#include <route4me.h>
#include <valgrind/valgrind.h>

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#ifdef ROUTE4ME_RESPONSE_OWNERSHIP_COUNTS
#include "ResponseOwnershipCounters.h"
#include <cstdint>
#endif

namespace {
constexpr std::size_t chunk_size = 4096;
constexpr std::size_t small_records = 8;
constexpr unsigned small_calls = 32;
constexpr unsigned interrupted_chunks = 2;
constexpr std::string_view prefix = "{\"data\":[";
constexpr std::string_view route =
    R"({"route_id":"00000000000000000000000000000001","parameters":{"route_name":"synthetic response memory route","is_roundtrip":false},"addresses":[{"address":"synthetic destination","lat":1.25,"lng":-2.5,"sequence_no":1}],"extension":[null,false,7]})";

struct Workload {
    std::size_t records = 0, expected_bytes = 0, delivered_bytes = 0;
    unsigned chunks = 0, interrupt_after = 0;
    char footer[128] = {};
    std::size_t footer_size = 0;
} workload;
std::size_t total_delivered_bytes = 0;
long long last_call_ns = 0, total_call_ns = 0;
unsigned timed_calls = 0;
#ifdef ROUTE4ME_RESPONSE_OWNERSHIP_COUNTS
constexpr bool ownership_counts = true;
std::size_t accepted_callbacks = 0, same_storage_results = 0, different_storage_results = 0;
std::uintptr_t received_storage = 0;
#else
constexpr bool ownership_counts = false;
#endif

class MemoryClient : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    std::string_view raw_view() const noexcept { return m_raw_resp; }
    std::size_t raw_capacity() const noexcept { return m_raw_resp.capacity(); }
};

bool write_all(int descriptor, const char* text, std::size_t size)
{
    while (size) {
        const auto written = ::write(descriptor, text, size);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) return false;
        text += written;
        size -= static_cast<std::size_t>(written);
    }
    return true;
}

bool failure(unsigned line)
{
    char message[96];
    const int size = std::snprintf(message, sizeof(message), "Response memory check failed at line %u\n", line);
    if (size > 0 && static_cast<std::size_t>(size) < sizeof(message))
        write_all(STDERR_FILENO, message, static_cast<std::size_t>(size));
    return false;
}
#define CHECK(condition) do { if (!(condition)) return failure(__LINE__); } while (false)

bool prepare(std::size_t records, bool interrupted = false)
{
    workload = {};
    workload.records = records;
    workload.interrupt_after = interrupted ? interrupted_chunks : 0;
    if (!records) return true; // A genuinely empty HTTP 200 body, not an empty JSON list.
    const int size = std::snprintf(workload.footer, sizeof(workload.footer),
        "],\"links\":{\"next\":null},\"meta\":{\"count\":%zu,\"source\":\"synthetic-memory\"}}", records);
    CHECK(size > 0 && static_cast<std::size_t>(size) < sizeof(workload.footer));
    workload.footer_size = static_cast<std::size_t>(size);
    workload.expected_bytes = prefix.size() + records * route.size() + records - 1 + workload.footer_size;
    return true;
}

// The entire producer's variable-size storage is one stack chunk. No string,
// stream or JSON fixture materializes the complete response before the SDK.
CURLcode stream_routes(curl_write_callback receiver, void* receiver_data)
{
    if (!workload.records) return CURLE_OK;
    char chunk[chunk_size];
    std::size_t used = 0;
    auto flush = [&]() -> CURLcode {
        if (!used) return CURLE_OK;
#ifdef ROUTE4ME_RESPONSE_OWNERSHIP_COUNTS
        // perform_request gives read_http_resp a request-local std::string.
        // Observe that real callback boundary, without retaining its object.
        const auto& body = *static_cast<const std::string*>(receiver_data);
        const auto prior_size = body.size();
#endif
        if (receiver(chunk, 1, used, receiver_data) != used) return CURLE_WRITE_ERROR;
#ifdef ROUTE4ME_RESPONSE_OWNERSHIP_COUNTS
        if (body.size() != prior_size + used) return CURLE_WRITE_ERROR;
        ++accepted_callbacks;
        received_storage = reinterpret_cast<std::uintptr_t>(body.data());
#endif
        workload.delivered_bytes += used;
        ++workload.chunks;
        used = 0;
        return workload.interrupt_after && workload.chunks == workload.interrupt_after ? CURLE_RECV_ERROR : CURLE_OK;
    };
    auto append = [&](std::string_view text) -> CURLcode {
        while (!text.empty()) {
            const auto count = std::min(text.size(), sizeof(chunk) - used);
            std::memcpy(chunk + used, text.data(), count);
            used += count;
            text.remove_prefix(count);
            if (used == sizeof(chunk)) {
                const auto result = flush();
                if (result != CURLE_OK) return result;
            }
        }
        return CURLE_OK;
    };
    auto result = append(prefix);
    if (result != CURLE_OK) return result;
    for (std::size_t i = 0; i < workload.records; ++i) {
        if (i && (result = append(",")) != CURLE_OK) return result;
        if ((result = append(route)) != CURLE_OK) return result;
    }
    result = append(std::string_view(workload.footer, workload.footer_size));
    return result == CURLE_OK ? flush() : result;
}

bool text_equals(const Json::Value& value, std::string_view expected)
{
    const char* begin = nullptr;
    const char* end = nullptr;
    return value.getString(&begin, &end) && std::string_view(begin, static_cast<std::size_t>(end - begin)) == expected;
}

bool check_response(MemoryClient& client)
{
    const std::string_view raw = client.raw_view();
    CHECK(raw.size() == workload.expected_bytes && raw.starts_with(prefix));
    CHECK(raw.ends_with(std::string_view(workload.footer, workload.footer_size)));
    // Keep every parsed value borrowed. In particular, get_raw_resp() would copy
    // the large buffer and is deliberately never called by this measurement.
    const Json::Value& value = client.get_json_resp();
    CHECK(value.isObject() && value.size() == 3);
    const Json::Value& rows = value["data"];
    CHECK(rows.isArray() && rows.size() == workload.records);
    CHECK(value["links"].isObject() && value["links"].size() == 1 && value["links"].isMember("next"));
    CHECK(value["links"]["next"].isNull());
    CHECK(value["meta"].isObject() && value["meta"].size() == 2);
    CHECK(value["meta"]["count"].isUInt64() && value["meta"]["count"].asUInt64() == workload.records);
    CHECK(text_equals(value["meta"]["source"], "synthetic-memory"));
    for (Json::ArrayIndex i = 0; i < rows.size(); ++i) {
        const Json::Value& row = rows[i];
        CHECK(row.isObject() && row.size() == 4);
        CHECK(text_equals(row["route_id"], "00000000000000000000000000000001"));
        const Json::Value& parameters = row["parameters"];
        CHECK(parameters.isObject() && parameters.size() == 2);
        CHECK(text_equals(parameters["route_name"], "synthetic response memory route"));
        CHECK(parameters["is_roundtrip"].isBool() && !parameters["is_roundtrip"].asBool());
        CHECK(row["addresses"].isArray() && row["addresses"].size() == 1);
        const Json::Value& address = row["addresses"][0];
        CHECK(address.isObject() && address.size() == 4);
        CHECK(text_equals(address["address"], "synthetic destination"));
        CHECK(address["lat"].isDouble() && address["lat"].asDouble() == 1.25);
        CHECK(address["lng"].isDouble() && address["lng"].asDouble() == -2.5);
        CHECK(address["sequence_no"].isInt() && address["sequence_no"].asInt() == 1);
        const Json::Value& extension = row["extension"];
        CHECK(extension.isArray() && extension.size() == 3 && extension[0].isNull());
        CHECK(extension[1].isBool() && !extension[1].asBool());
        CHECK(extension[2].isInt() && extension[2].asInt() == 7);
    }
    return true;
}

bool request(MemoryClient& client, std::size_t records, bool interrupted = false)
{
    CHECK(prepare(records, interrupted));
    const auto before = simulated_curl::transfers;
    const bool native = !ownership_counts && RUNNING_ON_VALGRIND == 0;
    timespec start{}, end{};
#ifdef ROUTE4ME_RESPONSE_OWNERSHIP_COUNTS
    received_storage = 0;
    response_ownership::begin(client.get_json_resp());
#endif
    if (native) CHECK(::clock_gettime(CLOCK_MONOTONIC, &start) == 0);
    const int result = client.get_routes_web_v5();
#ifdef ROUTE4ME_RESPONSE_OWNERSHIP_COUNTS
    response_ownership::finish();
    if (!client.raw_view().empty()) {
        if (received_storage == reinterpret_cast<std::uintptr_t>(client.raw_view().data()))
            ++same_storage_results;
        else
            ++different_storage_results;
    }
#endif
    if (native) {
        CHECK(::clock_gettime(CLOCK_MONOTONIC, &end) == 0);
        last_call_ns = static_cast<long long>(end.tv_sec - start.tv_sec) * 1000000000LL +
                       static_cast<long long>(end.tv_nsec - start.tv_nsec);
        CHECK(last_call_ns >= 0);
        total_call_ns += last_call_ns;
        ++timed_calls;
    }
    total_delivered_bytes += workload.delivered_bytes;
    CHECK(simulated_curl::transfers == before + 1 && simulated_curl::detached());
    const auto& captured = simulated_curl::captured;
    CHECK(captured.method == "GET" && captured.payload.empty());
    CHECK(captured.url == "https://wh.route4me.com/modules/webapi/v5.0/routes?api_key=memory-dummy-key");
    CHECK(captured.headers.size() == 2 && captured.headers[0] == "Content-Type: application/json" &&
          captured.headers[1] == "Accept: application/json");
    CHECK(!simulated_curl::usedHeaderCallback && !simulated_curl::usedMime && !simulated_curl::usedVerbose);
    if (interrupted) {
        CHECK(result == CRoute4Me::ERR_CURL_RESP);
        CHECK(workload.chunks == interrupted_chunks && workload.delivered_bytes == interrupted_chunks * chunk_size);
        CHECK(workload.delivered_bytes < workload.expected_bytes);
    } else if (!records) {
        CHECK(result == CRoute4Me::ERR_CURL_EMPTY && !workload.chunks && !workload.delivered_bytes);
    } else {
        CHECK(result == 0 && workload.delivered_bytes == workload.expected_bytes);
        CHECK(workload.chunks == (workload.expected_bytes + chunk_size - 1) / chunk_size);
        return check_response(client);
    }
    CHECK(client.raw_view().empty());
    const Json::Value& value = client.get_json_resp();
    CHECK(value.isNull());
    return true;
}

// Read RSS without iostream/stdio buffers or a heap-owned copy of /proc data.
long rss_kib()
{
    const int descriptor = ::open("/proc/self/smaps_rollup", O_RDONLY | O_CLOEXEC);
    if (descriptor < 0) return -1;
    char buffer[4096];
    std::size_t used = 0;
    while (used < sizeof(buffer)) {
        const auto count = ::read(descriptor, buffer + used, sizeof(buffer) - used);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) break;
        used += static_cast<std::size_t>(count);
    }
    ::close(descriptor);
    std::string_view text(buffer, used);
    const auto field = text.find("\nRss:");
    if (field == std::string_view::npos) return -1;
    text.remove_prefix(field + 5);
    while (!text.empty() && text.front() == ' ') text.remove_prefix(1);
    long rss = -1;
    const auto number = std::from_chars(text.data(), text.data() + text.size(), rss);
    return number.ec == std::errc{} ? rss : -1;
}

bool snapshot(const char* scenario, const char* label, std::size_t large_records, const MemoryClient* client)
{
    const bool profiled = RUNNING_ON_VALGRIND != 0;
    const long rss = profiled || ownership_counts ? -1 : rss_kib();
    char phase[96];
    const int phase_size = std::snprintf(phase, sizeof(phase), "%s-%s", scenario, label);
    CHECK(phase_size > 0 && static_cast<std::size_t>(phase_size) < sizeof(phase));
    if (profiled) {
        char command[128];
        const int command_size = std::snprintf(command, sizeof(command), "xtmemory %s.kcg", phase);
        CHECK(command_size > 0 && static_cast<std::size_t>(command_size) < sizeof(command));
        CHECK(VALGRIND_MONITOR_COMMAND(command) == 0);
    }
    char observation[768];
    const int size = std::snprintf(observation, sizeof(observation),
        "phase=%s mode=%s large_records=%zu small_records=%zu small_calls=%u workload_records=%zu "
        "payload_bytes_expected=%zu payload_bytes_delivered=%zu payload_bytes_total=%zu chunks=%u "
        "transfers=%u client_present=%d raw_size=%zu raw_capacity=%zu rss_kib=%ld rss_status=%s "
        "sdk_call_ns_last=%lld sdk_call_ns_total=%lld sdk_calls_timed=%u timing_status=%s\n",
        phase, ownership_counts ? "ownership-counts" : profiled ? "valgrind" : "native", large_records,
        std::string_view(scenario) == "tiny-only" ? std::size_t{1} : small_records, small_calls, workload.records,
        workload.expected_bytes, workload.delivered_bytes, total_delivered_bytes, workload.chunks,
        simulated_curl::transfers, client != nullptr, client ? client->raw_view().size() : 0,
        client ? client->raw_capacity() : 0, rss,
        ownership_counts ? "instrumented-unavailable" : profiled ? "profiled-unavailable" : rss < 0 ? "unavailable" : "available",
        profiled || ownership_counts ? -1LL : last_call_ns, profiled || ownership_counts ? -1LL : total_call_ns, timed_calls,
        ownership_counts ? "instrumented-unavailable" : profiled ? "profiled-unavailable" : timed_calls ? "available" : "no-calls");
    CHECK(size > 0 && static_cast<std::size_t>(size) < sizeof(observation));
    CHECK(write_all(STDOUT_FILENO, observation, static_cast<std::size_t>(size)));
#ifdef ROUTE4ME_RESPONSE_OWNERSHIP_COUNTS
    const auto& counts = response_ownership::totals();
    const int count_size = std::snprintf(observation, sizeof(observation),
        "ownership_phase=%s accepted_body_callbacks=%zu accepted_body_bytes=%zu "
        "raw_same_storage_results=%zu raw_different_storage_results=%zu "
        "response_copy_assign_null=%zu response_copy_assign_value=%zu "
        "response_move_assign_null=%zu response_move_assign_value=%zu\n",
        phase, accepted_callbacks, total_delivered_bytes, same_storage_results, different_storage_results,
        counts.copy_null, counts.copy_value, counts.move_null, counts.move_value);
    CHECK(count_size > 0 && static_cast<std::size_t>(count_size) < sizeof(observation));
    CHECK(write_all(STDOUT_FILENO, observation, static_cast<std::size_t>(count_size)));
#endif
    return true;
}

bool small_sequence(MemoryClient& client, const char* scenario, std::size_t large_records, bool after_large,
                    std::size_t records = small_records)
{
    CHECK(request(client, records));
    CHECK(snapshot(scenario, after_large ? "small-after-large" : "small", large_records, &client));
    for (unsigned i = 1; i < small_calls; ++i) CHECK(request(client, records));
    return snapshot(scenario, after_large ? "small-after-large-repeated" : "small-repeated", large_records, &client);
}

bool run(MemoryClient& client, const char* scenario, std::size_t large_records)
{
    if (std::string_view(scenario) == "tiny-only")
        return small_sequence(client, scenario, large_records, false, 1);
    if (std::string_view(scenario) == "small-only")
        return small_sequence(client, scenario, large_records, false);
    CHECK(request(client, large_records));
    CHECK(snapshot(scenario, "large", large_records, &client));
    if (std::string_view(scenario) == "large-only") return true;
    CHECK(small_sequence(client, scenario, large_records, true));
    CHECK(request(client, 0));
    CHECK(snapshot(scenario, "empty", large_records, &client));
    CHECK(request(client, large_records));
    CHECK(snapshot(scenario, "large-before-interruption", large_records, &client));
    CHECK(request(client, large_records, true));
    CHECK(snapshot(scenario, "interrupted", large_records, &client));
    CHECK(request(client, small_records));
    CHECK(simulated_curl::transfers == small_calls + 5);
    return snapshot(scenario, "recovery", large_records, &client);
}
}

int main(int argc, char** argv)
{
#ifdef ROUTE4ME_RESPONSE_OWNERSHIP_COUNTS
    if (RUNNING_ON_VALGRIND || !response_ownership::calibrate()) {
        constexpr char message[] = "Ownership counts require native execution and calibrated assignment wrappers.\n";
        write_all(STDERR_FILENO, message, sizeof(message) - 1);
        return 1;
    }
    constexpr char calibrated[] = "ownership_observer=jsoncpp-assignment calibration=passed timing=disabled\n";
    if (!write_all(STDOUT_FILENO, calibrated, sizeof(calibrated) - 1)) return 1;
#endif
    if (argc < 2 || argc > 3 || (std::string_view(argv[1]) != "tiny-only" && std::string_view(argv[1]) != "small-only" &&
        std::string_view(argv[1]) != "large-only" && std::string_view(argv[1]) != "mixed")) {
        constexpr char usage[] = "Usage: ResponseMemoryMeasurement tiny-only|small-only|large-only|mixed [LARGE_RECORDS:256..65536]\n";
        write_all(STDERR_FILENO, usage, sizeof(usage) - 1);
        return 2;
    }
    std::size_t large_records = 4096;
    if (argc == 3) {
        const char* end = argv[2] + std::strlen(argv[2]);
        const auto parsed = std::from_chars(argv[2], end, large_records);
        if (parsed.ec != std::errc{} || parsed.ptr != end || large_records < 256 || large_records > 65536) {
            constexpr char message[] = "LARGE_RECORDS must be an integer from 256 through 65536.\n";
            write_all(STDERR_FILENO, message, sizeof(message) - 1);
            return 2;
        }
    }
    simulated_curl::streamResponse = stream_routes;
    simulated_curl::status = 200;
    if (!snapshot(argv[1], "baseline", large_records, nullptr)) return 1;
    CRoute4Me::init();
    bool passed;
    {
        MemoryClient client("memory-dummy-key");
        passed = snapshot(argv[1], "client-ready", large_records, &client) && run(client, argv[1], large_records);
    }
    const bool after_destruction = snapshot(argv[1], "after-client-destruction", large_records, nullptr);
    CRoute4Me::cleanup();
    const bool after_cleanup = snapshot(argv[1], "after-curl-cleanup", large_records, nullptr);
    simulated_curl::streamResponse = nullptr;
    return passed && after_destruction && after_cleanup ? 0 : 1;
}
