#include "SimulatedCurl.h"
#include <route4me.h>
#ifdef ROUTE4ME_PROFILE_CLIENT_REUSE
#include <valgrind/valgrind.h>
#endif

#include <algorithm>
#include <array>
#include <charconv>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <time.h>
#include <unistd.h>
#include <vector>

namespace {
using namespace simulated_curl;
constexpr unsigned max_callers = 8;
constexpr std::array<const char*, max_callers> keys{{
    "reuse-fixture-0", "reuse-fixture-1", "reuse-fixture-2", "reuse-fixture-3",
    "reuse-fixture-4", "reuse-fixture-5", "reuse-fixture-6", "reuse-fixture-7"}};
enum class Policy { isolated, reused };
enum class Reply { small, outlier, malformed, empty, failure };
enum Phase { construction, cold_request, warm_request, destruction, phases };
struct Timings { std::array<std::int64_t, phases> cpu{}, wall{}; };
unsigned active_caller = 0, active_sequence = 0;
Reply active_reply = Reply::small;
std::size_t delivered = 0;

class Client : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    std::string_view raw() const noexcept { return m_raw_resp; }
    std::size_t capacity() const noexcept { return m_raw_resp.capacity(); }
};
using Clients = std::array<std::optional<Client>, max_callers>;

bool failure(unsigned line)
{
    std::fprintf(stderr, "Serial client reuse check failed at line %u\n", line);
    return false;
}
#define CHECK(condition) do { if (!(condition)) return failure(__LINE__); } while (false)

std::int64_t now(clockid_t clock)
{
    timespec value{};
    if (clock_gettime(clock, &value) != 0) throw std::runtime_error("measurement clock unavailable");
    return static_cast<std::int64_t>(value.tv_sec) * 1000000000 + value.tv_nsec;
}

template<class Operation>
int timed(Timings* timings, Phase phase, Operation operation)
{
    if (!timings) return operation();
    const auto wall = now(CLOCK_MONOTONIC);
    const auto cpu = now(CLOCK_THREAD_CPUTIME_ID);
    const int result = operation();
    const auto cpu_end = now(CLOCK_THREAD_CPUTIME_ID);
    const auto wall_end = now(CLOCK_MONOTONIC);
    timings->cpu[phase] += cpu_end - cpu;
    timings->wall[phase] += wall_end - wall;
    return result;
}

CURLcode stream_reply(curl_write_callback receiver, void* context)
{
    delivered = 0;
    auto send = [&](std::string_view part) {
        if (receiver(const_cast<char*>(part.data()), 1, part.size(), context) != part.size()) return false;
        delivered += part.size();
        return true;
    };
    if (active_reply == Reply::empty) return CURLE_OK;
    if (active_reply == Reply::malformed) return send("{") ? CURLE_OK : CURLE_WRITE_ERROR;
    char prefix[128];
    const int length = std::snprintf(prefix, sizeof(prefix),
        "{\"caller\":%u,\"sequence\":%u,\"markers\":[null,false,0],\"padding\":\"", active_caller, active_sequence);
    if (length <= 0 || static_cast<std::size_t>(length) >= sizeof(prefix) ||
        !send(std::string_view(prefix, static_cast<std::size_t>(length)))) return CURLE_WRITE_ERROR;
    static constexpr auto padding = [] { std::array<char, 4096> value{}; value.fill('x'); return value; }();
    std::size_t remaining = active_reply == Reply::outlier ? 65536 : 16;
    while (remaining) {
        const auto count = std::min(remaining, padding.size());
        if (!send(std::string_view(padding.data(), count))) return CURLE_WRITE_ERROR;
        remaining -= count;
    }
    return send("\"}") ? CURLE_OK : CURLE_WRITE_ERROR;
}

bool response_matches(Client& client, unsigned caller, unsigned sequence, std::size_t padding)
{
    const auto& value = client.get_json_resp();
    CHECK(value.isObject() && value.size() == 4 && value["caller"].isUInt() && value["caller"].asUInt() == caller &&
          value["sequence"].isUInt() && value["sequence"].asUInt() == sequence);
    const auto& markers = value["markers"];
    CHECK(markers.isArray() && markers.size() == 3 && markers[0].isNull() &&
          markers[1].isBool() && !markers[1].asBool() && markers[2] == 0);
    const char* begin = nullptr;
    const char* end = nullptr;
    CHECK(value["padding"].getString(&begin, &end) && static_cast<std::size_t>(end - begin) == padding);
    CHECK(client.raw().starts_with("{\"caller\":") && client.raw().ends_with("\"}"));
    return true;
}

bool snapshot(const char* phase, const Clients* clients = nullptr)
{
#ifdef ROUTE4ME_PROFILE_CLIENT_REUSE
    CHECK(RUNNING_ON_VALGRIND != 0);
    char command[96];
    const int length = std::snprintf(command, sizeof(command), "xtmemory %s.kcg", phase);
    CHECK(length > 0 && static_cast<std::size_t>(length) < sizeof(command));
    CHECK(VALGRIND_MONITOR_COMMAND(command) == 0);
    std::size_t raw_size = 0, raw_capacity = 0;
    unsigned live = 0;
    if (clients) for (const auto& client : *clients) if (client) {
        ++live;
        raw_size += client->raw().size();
        raw_capacity += client->capacity();
    }
    char output[256];
    const int size = std::snprintf(output, sizeof(output),
        "phase=%s clients=%u raw_size=%zu raw_capacity=%zu transfers=%u timing=unavailable-under-profile\n",
        phase, live, raw_size, raw_capacity, transfers);
    CHECK(size > 0 && static_cast<std::size_t>(size) < sizeof(output));
    std::size_t written = 0;
    while (written < static_cast<std::size_t>(size)) {
        const auto count = ::write(STDOUT_FILENO, output + written, static_cast<std::size_t>(size) - written);
        if (count < 0 && errno == EINTR) continue;
        CHECK(count > 0);
        written += static_cast<std::size_t>(count);
    }
    return true;
#else
    (void)phase; (void)clients;
    return false;
#endif
}

bool workload(Policy policy, unsigned callers, unsigned repetitions, Timings* timings, bool edge_cases, bool profile)
{
    Clients clients;
    std::array<int, max_callers> last_sequence;
    last_sequence.fill(-1);
    std::array<std::string, max_callers> urls;
    for (unsigned i = 0; i < callers; ++i)
        urls[i] = std::string("https://wh.route4me.com/modules/api/v5.0/vehicles/unit?api_key=") + keys[i];
    const auto start_transfers = transfers;
    if (policy == Policy::reused && repetitions)
        for (unsigned i = 0; i < callers; ++i)
            timed(timings, construction, [&] { clients[i].emplace(keys[i]); return 0; });
    if (profile) CHECK(snapshot("ready", &clients));

    auto issue = [&](unsigned caller, unsigned sequence, Reply reply) -> bool {
        std::optional<Client> temporary;
        if (policy == Policy::isolated)
            timed(timings, construction, [&] { temporary.emplace(keys[caller]); return 0; });
        Client& client = policy == Policy::isolated ? *temporary : *clients[caller];
        active_caller = caller; active_sequence = sequence; active_reply = reply; delivered = 0;
        transferResult = reply == Reply::failure ? CURLE_RECV_ERROR : CURLE_OK;
        const auto before = transfers;
        const auto phase = policy == Policy::isolated || last_sequence[caller] < 0 ? cold_request : warm_request;
        const int result = timed(timings, phase, [&] { return client.get_vehicle_v5("unit"); });
        transferResult = CURLE_OK;
        CHECK(transfers == before + 1 && detached() && captured.method == "GET" &&
              captured.url == urls[caller] && captured.payload.empty() && captured.headers.size() == 2 &&
              captured.headers[0] == "Content-Type: application/json" && captured.headers[1] == "Accept: application/json" &&
              !usedMime && !usedHeaderCallback && !usedVerbose);
        if (reply == Reply::small || reply == Reply::outlier) {
            CHECK(result == 0 && client.raw().size() == delivered);
            CHECK(response_matches(client, caller, sequence, reply == Reply::outlier ? 65536 : 16));
            last_sequence[caller] = static_cast<int>(sequence);
        } else {
            CHECK(result == (reply == Reply::malformed ? CRoute4Me::ERR_JSON :
                             reply == Reply::empty ? CRoute4Me::ERR_CURL_EMPTY : CRoute4Me::ERR_CURL_RESP));
            CHECK(client.get_json_resp().isNull());
            CHECK(client.raw() == (reply == Reply::malformed ? "{" : ""));
            last_sequence[caller] = -1;
        }
        if (policy == Policy::reused) for (unsigned i = 0; i < callers; ++i) {
            if (i == caller) continue;
            if (last_sequence[i] < 0) CHECK(clients[i]->get_json_resp().isNull() && clients[i]->raw().empty());
            else CHECK(response_matches(*clients[i], i, static_cast<unsigned>(last_sequence[i]), 16));
        }
        captured = {}; // Do not retain the mock's last URL/header allocation in memory snapshots.
        if (temporary) timed(timings, destruction, [&] { temporary.reset(); return 0; });
        return true;
    };

    for (unsigned round = 0; round < repetitions; ++round)
        for (unsigned caller = 0; caller < callers; ++caller) CHECK(issue(caller, round, Reply::small));
    CHECK(transfers - start_transfers == callers * repetitions);
    if (profile) CHECK(snapshot("drained", &clients));
    if (edge_cases && callers && repetitions) {
        constexpr std::array<Reply, 6> replies{{Reply::outlier, Reply::small, Reply::malformed, Reply::empty, Reply::failure, Reply::small}};
        constexpr std::array<const char*, 6> labels{{"outlier-drained", "small-after-outlier", "malformed-drained",
                                                  "empty-drained", "failed-drained", "recovered"}};
        for (unsigned i = 0; i < replies.size(); ++i) {
            CHECK(issue(0, repetitions + i, replies[i]));
            if (profile) CHECK(snapshot(labels[i], &clients));
        }
        CHECK(transfers - start_transfers == callers * repetitions + replies.size());
    }
    for (auto& client : clients) if (client)
        timed(timings, destruction, [&] { client.reset(); return 0; });
    if (profile) CHECK(snapshot("clients-destroyed", &clients));
    return true;
}

std::int64_t sum(const std::array<std::int64_t, phases>& values)
{
    std::int64_t total = 0;
    for (auto value : values) total += value;
    return total;
}

void distribution(const char* metric, std::vector<double> values)
{
    std::sort(values.begin(), values.end());
    const auto last = values.size() - 1;
    std::cout << ",\"" << metric << "_p25\":" << values[last / 4]
              << ",\"" << metric << "_p50\":" << values[last / 2]
              << ",\"" << metric << "_p75\":" << values[3 * last / 4];
}

bool measurement()
{
    // Warm process-global libraries, not any client used by a measured arm.
    CHECK(workload(Policy::isolated, 1, 2, nullptr, false, false));
    CHECK(workload(Policy::reused, 1, 2, nullptr, false, false));
    struct Cell { unsigned callers, repetitions; };
    std::vector<Cell> cells;
    for (unsigned callers : {1U, 2U, 8U}) for (unsigned repetitions : {0U, 1U, 8U, 64U}) cells.push_back({callers, repetitions});
    std::array<std::array<Timings, 2>, 32> samples;
    for (std::size_t offset = 0; offset < cells.size(); ++offset) {
        const auto cell = cells[offset];
        for (unsigned pair = 0; pair < samples.size(); ++pair) {
            for (unsigned turn = 0; turn < 2; ++turn) {
                const unsigned arm = (pair + turn + offset) % 2;
                samples[pair][arm] = {};
                CHECK(workload(arm ? Policy::reused : Policy::isolated, cell.callers, cell.repetitions,
                               &samples[pair][arm], false, false));
            }
            std::cout << "{\"pair\":" << pair << ",\"callers\":" << cell.callers << ",\"repetitions\":" << cell.repetitions;
            for (unsigned arm = 0; arm < 2; ++arm) {
                const auto& timing = samples[pair][arm];
                std::cout << ",\"" << (arm ? "reused" : "isolated") << "\":{\"sdk_lifecycle_cpu_ns\":" << sum(timing.cpu)
                          << ",\"sdk_lifecycle_wall_ns\":" << sum(timing.wall)
                          << ",\"construction_cpu_ns\":" << timing.cpu[construction]
                          << ",\"cold_request_cpu_ns\":" << timing.cpu[cold_request]
                          << ",\"warm_request_cpu_ns\":" << timing.cpu[warm_request]
                          << ",\"destruction_cpu_ns\":" << timing.cpu[destruction] << '}';
            }
            std::cout << "}\n";
        }
        for (unsigned arm = 0; arm < 2; ++arm) {
            std::vector<double> cpu, wall, throughput, cold, warm;
            const unsigned requests = cell.callers * cell.repetitions;
            for (const auto& pair : samples) {
                const auto& timing = pair[arm];
                CHECK(!requests || (sum(timing.cpu) > 0 && sum(timing.wall) > 0));
                cpu.push_back(static_cast<double>(sum(timing.cpu)));
                wall.push_back(static_cast<double>(sum(timing.wall)));
                throughput.push_back(requests ? requests * 1e9 / sum(timing.wall) : 0);
                const unsigned cold_calls = arm && requests ? cell.callers : requests;
                const unsigned warm_calls = requests - cold_calls;
                cold.push_back(cold_calls ? static_cast<double>(timing.cpu[cold_request]) / cold_calls : 0);
                warm.push_back(warm_calls ? static_cast<double>(timing.cpu[warm_request]) / warm_calls : 0);
            }
            std::cout << "{\"summary\":\"" << (arm ? "reused" : "isolated") << "\",\"callers\":" << cell.callers
                      << ",\"repetitions\":" << cell.repetitions << ",\"samples\":32,\"requests\":" << requests;
            distribution("sdk_lifecycle_cpu_ns", cpu); distribution("sdk_lifecycle_wall_ns", wall);
            distribution("sdk_requests_per_timed_second", throughput); distribution("cold_request_cpu_ns", cold);
            distribution("warm_request_cpu_ns", warm);
            std::cout << "}\n";
        }
        if (cell.repetitions) {
            std::vector<double> ratios;
            for (const auto& pair : samples) ratios.push_back(static_cast<double>(sum(pair[1].cpu)) / sum(pair[0].cpu));
            std::cout << "{\"summary\":\"paired\",\"callers\":" << cell.callers << ",\"repetitions\":" << cell.repetitions;
            distribution("reused_over_isolated_cpu", ratios);
            std::cout << "}\n";
        }
    }
    return true;
}
}

int main(int argc, char** argv)
{
    if (argc < 2) return 2;
    const std::string_view mode(argv[1]);
    unsigned callers = 0, repetitions = 0;
    Policy policy = Policy::isolated;
    if (mode == "profile") {
        if (argc != 5 || (std::string_view(argv[2]) != "isolated" && std::string_view(argv[2]) != "reused")) return 2;
        policy = std::string_view(argv[2]) == "reused" ? Policy::reused : Policy::isolated;
        for (unsigned i = 0; i < 2; ++i) {
            const std::string_view input(argv[i + 3]);
            auto& value = i ? repetitions : callers;
            const auto parsed = std::from_chars(input.data(), input.data() + input.size(), value);
            if (parsed.ec != std::errc{} || parsed.ptr != input.data() + input.size()) return 2;
        }
        if ((callers != 1 && callers != 8) || (repetitions != 1 && repetitions != 64)) return 2;
    } else if (argc != 2 || (mode != "check" && mode != "timing")) return 2;
    streamResponse = stream_reply;
    status = 200;
    if (mode == "profile" && !snapshot("baseline")) return 1;
    CRoute4Me::init();
    bool passed = true;
    if (mode == "profile") passed = snapshot("global-ready") && workload(policy, callers, repetitions, nullptr, true, true);
    else if (mode == "timing") passed = measurement();
    else for (Policy arm : {Policy::isolated, Policy::reused}) {
        passed = passed && workload(arm, 0, 1, nullptr, false, false) && workload(arm, 2, 0, nullptr, false, false)
                 && workload(arm, 2, 3, nullptr, true, false);
    }
    CRoute4Me::cleanup();
    if (mode == "profile") passed = snapshot("global-cleanup") && passed;
    streamResponse = nullptr;
    return passed ? 0 : 1;
}
