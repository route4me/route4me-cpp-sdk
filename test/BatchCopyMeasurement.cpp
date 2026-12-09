#include "SimulatedCurl.h"
#include <route4me.h>

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <time.h>
#include <vector>

namespace {
using namespace simulated_curl;
constexpr unsigned calls = 128;
std::int64_t capturedAt = 0;

std::int64_t now(clockid_t clock)
{
    timespec time{};
    if (clock_gettime(clock, &time) != 0) throw std::runtime_error("measurement clock unavailable");
    return static_cast<std::int64_t>(time.tv_sec) * 1000000000 + time.tv_nsec;
}

void capture(const CapturedRequest&) { capturedAt = now(CLOCK_THREAD_CPUTIME_ID); }

bool run(unsigned count)
{
    Json::Value orders(Json::arrayValue);
    for (unsigned i = 0; i < count; ++i) {
        auto& order = orders[i];
        order["address_alias"] = "Depot / caf\xc3\xa9 " + std::to_string(i / 2);
        if ((i / 2) % 2 == 0) {
            order["is_pending"] = false;
            order["extension"]["amount"] = 0;
            order["extension"]["unset"] = Json::Value();
            order["extension"]["id"] = Json::UInt64(9007199254740993ULL);
        }
    }
    const Json::Value original(orders);
    Json::Value expected(Json::objectValue);
    expected["data"] = orders;
    const std::string payload = Json::FastWriter().write(expected);
    const std::string url = "https://wh.route4me.com/modules/api/v5.0/orders-platform/batch-create?api_key=fixture%26key";
    const std::vector<std::string> headers{"Content-Type: application/json", "Accept: application/json"};
    response = "{\"status\":true,\"async\":true}";
    CRoute4Me sdk("fixture&key");
    Json::Value seed(Json::arrayValue);
    seed.append(Json::Value(Json::objectValue));
    if (sdk.batch_create_orders_v5(seed) != 0) return false;
    const Json::Value previous = sdk.get_json_resp();
    onRequest = capture;

    std::int64_t cpuTotal = 0, wallTotal = 0, captureTotal = 0;
    for (unsigned i = 0; i < calls + 4; ++i) {
        const auto before = transfers;
        capturedAt = 0;
        const auto wallStart = now(CLOCK_MONOTONIC);
        const auto cpuStart = now(CLOCK_THREAD_CPUTIME_ID);
        const int result = sdk.batch_create_orders_v5(orders);
        const auto cpuEnd = now(CLOCK_THREAD_CPUTIME_ID);
        const auto wallEnd = now(CLOCK_MONOTONIC);
        // Preparation, warm-up, wire/response checks and printing are not timed.
        if (orders != original || !detached() || sdk.get_raw_resp() != response || sdk.get_json_resp() != previous)
            return false;
        if (count == 0) {
            if (result != CRoute4Me::ERR_PARAM || transfers != before || capturedAt != 0) return false;
        } else if (result != 0 || transfers != before + 1 || capturedAt <= cpuStart ||
                   captured.method != "POST" || captured.url != url || captured.payload != payload ||
                   captured.headers != headers || usedMime || usedHeaderCallback) {
            return false;
        }
        if (i >= 4) {
            cpuTotal += cpuEnd - cpuStart;
            wallTotal += wallEnd - wallStart;
            if (capturedAt) captureTotal += capturedAt - cpuStart;
        }
    }
    onRequest = nullptr;
    std::cout << "{\"orders\":" << count << ",\"calls\":" << calls
              << ",\"transfers\":" << (count ? calls : 0)
              << ",\"payload_bytes\":" << (count ? payload.size() : 0)
              << ",\"mock_call_cpu_ns\":" << cpuTotal
              << ",\"mock_call_wall_ns\":" << wallTotal
              << ",\"through_capture_cpu_ns\":" << captureTotal << "}\n";
    return true;
}
}

int main(int argc, char** argv)
{
    if (argc != 2) return 2;
    const std::string value(argv[1]);
    unsigned count;
    if (value == "0") count = 0;
    else if (value == "1") count = 1;
    else if (value == "16") count = 16;
    else if (value == "256") count = 256;
    else return 2;
    CRoute4Me::init();
    const bool passed = run(count);
    CRoute4Me::cleanup();
    if (!passed) std::cerr << "Batch-copy measurement failed a request or response check\n";
    return passed ? 0 : 1;
}
