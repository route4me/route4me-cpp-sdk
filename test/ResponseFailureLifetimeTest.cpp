#include "SimulatedCurl.h"
#include <route4me.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <new>
#include <string>
#include <vector>

namespace {
bool fail_next_allocation = false;
unsigned allocation_failures = 0;
unsigned released_headers = 0;
bool released_before_detachment = false;

enum class Failure { allocation, unwind };
Failure failure = Failure::allocation;
struct InjectedUnwind {};
bool attached_during_delivery = false;
std::size_t accepted_bytes = 0;

bool check(bool condition, int line)
{
    if (!condition) std::cerr << "Response lifetime check failed at line " << line << '\n';
    return condition;
}
#define CHECK(condition) do { if (!check((condition), __LINE__)) return false; } while (false)

CURLcode deliver(curl_write_callback receiver, void* context)
{
    attached_during_delivery = !simulated_curl::detached();
    // A complete JSON body padded with whitespace forces response-string growth.
    // Its storage and the fault controls do not allocate while the fault is armed.
    char chunk[4096];
    std::fill_n(chunk, sizeof(chunk), ' ');
    constexpr char json[] = R"({"data":[],"meta":{"source":"synthetic chunk"}})";
    std::memcpy(chunk, json, sizeof(json) - 1);
    if (failure == Failure::allocation) {
        struct Disarm { ~Disarm() { fail_next_allocation = false; } } disarm;
        fail_next_allocation = true;
        accepted_bytes = receiver(chunk, 1, sizeof(chunk), context);
        return accepted_bytes == sizeof(chunk) ? CURLE_OK : CURLE_WRITE_ERROR;
    }
    accepted_bytes = receiver(chunk, 1, sizeof(chunk), context);
    if (accepted_bytes != sizeof(chunk)) return CURLE_WRITE_ERROR;
    // Throw from the intercepted transfer after attachment and buffer allocation.
    // This exercises C++ scope unwinding, not a promise that libcurl throws.
    throw InjectedUnwind{};
}

bool empty_response(CRoute4Me& client)
{
    return client.get_raw_resp().empty() && client.get_json_resp().isNull();
}

bool recover(CRoute4Me& client)
{
    using namespace simulated_curl;
    streamResponse = nullptr;
    response = R"({"data":[{"route_id":"recovered"}],"meta":{"page":1}})";
    const auto before = transfers;
    const auto headers_before = released_headers;
    CHECK(client.get_routes_web_v5() == 0 && client.get_err_code() == 0);
    CHECK(transfers == before + 1 && detached());
    CHECK(released_headers == headers_before + 1 && !released_before_detachment);
    CHECK(captured.method == "GET" && captured.payload.empty());
    CHECK(captured.url == "https://wh.route4me.com/modules/webapi/v5.0/routes?api_key=lifetime-dummy-key");
    CHECK(captured.headers == std::vector<std::string>({"Content-Type: application/json", "Accept: application/json"}));
    CHECK(client.get_raw_resp() == response);
    const Json::Value& parsed = client.get_json_resp();
    CHECK(parsed["data"].size() == 1 && parsed["data"][0]["route_id"] == "recovered");
    CHECK(parsed["meta"]["page"] == 1);
    return true;
}

bool exercise(CRoute4Me& client, Failure mode)
{
    using namespace simulated_curl;
    failure = mode;
    accepted_bytes = 0;
    attached_during_delivery = false;
    const auto before = transfers;
    const auto headers_before = released_headers;
    const auto failures_before = allocation_failures;
    streamResponse = deliver;
    bool unwound = false;
    int result = 0;
    try {
        result = client.get_routes_web_v5();
    } catch (const InjectedUnwind&) {
        unwound = true;
    }
    streamResponse = nullptr;
    CHECK(transfers == before + 1 && attached_during_delivery && detached());
    CHECK(released_headers == headers_before + 1 && !released_before_detachment);
    CHECK(!fail_next_allocation && empty_response(client));
    if (mode == Failure::allocation) {
        CHECK(!unwound && result == CRoute4Me::ERR_CURL_RESP && client.get_err_code() == result);
        CHECK(allocation_failures == failures_before + 1 && accepted_bytes == 0);
    } else {
        CHECK(unwound && accepted_bytes == 4096 && allocation_failures == failures_before);
    }
    return recover(client);
}
} // namespace

// The replacement is confined to this standalone test binary. A linker --wrap
// of operator new would miss string growth implemented inside shared libstdc++.
// Fail only the allocation attempted by the actual SDK response callback.
void* operator new(std::size_t size)
{
    if (fail_next_allocation) {
        fail_next_allocation = false;
        ++allocation_failures;
        throw std::bad_alloc();
    }
    if (void* memory = std::malloc(size ? size : 1)) return memory;
    throw std::bad_alloc();
}

void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }

extern "C" void __real_curl_slist_free_all(curl_slist*);
extern "C" void __wrap_curl_slist_free_all(curl_slist* headers)
{
    if (headers) {
        ++released_headers;
        released_before_detachment |= !simulated_curl::detached();
    }
    __real_curl_slist_free_all(headers);
}

int main()
{
    CRoute4Me::init();
    bool passed = false;
    try {
        CRoute4Me client("lifetime-dummy-key");
        passed = recover(client) && exercise(client, Failure::allocation) && exercise(client, Failure::unwind);
    } catch (...) {
        std::cerr << "Unexpected exception escaped the response lifetime checks\n";
    }
    simulated_curl::streamResponse = nullptr;
    CRoute4Me::cleanup();
    return passed && simulated_curl::detached() && !released_before_detachment ? 0 : 1;
}
