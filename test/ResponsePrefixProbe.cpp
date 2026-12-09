// The callback has internal linkage. Each measurement target includes the
// translation unit from its separately pinned SDK checkout.
#include "route4me.cpp"
#include <array>
#include <cstdint>
#include <malloc.h>
#include <utility>
#include <valgrind/valgrind.h>

namespace {
constexpr std::size_t bodySize = 16384;
using Bytes = std::array<char, bodySize>;

void beginRange(const char* tag, const void* old, std::size_t length)
{
    VALGRIND_PRINTF("R4PREFIX begin %s %lx %lu\n", tag,
                    reinterpret_cast<unsigned long>(old), static_cast<unsigned long>(length));
}

void endRange(const void* current)
{
    VALGRIND_PRINTF("R4PREFIX end %lx\n", reinterpret_cast<unsigned long>(current));
}

bool callbacks(Bytes& input, unsigned chunks)
{
#ifdef ROUTE4ME_REALLOC_RESPONSE
    CRoute4Me::http_resp body{static_cast<char*>(std::malloc(1)), 0};
    if (!body.memory) return false;
    auto data = [&] { return body.memory; };
    auto size = [&] { return body.size; };
#else
    std::string body;
    auto data = [&] { return body.data(); };
    auto size = [&] { return body.size(); };
#endif
    bool ok = true;
    const auto chunk = input.size() / chunks;
    auto* volatile callback = &read_http_resp; // Match indirect invocation by libcurl.
    for (std::size_t start = 0; start < input.size(); start += chunk) {
        const auto old = reinterpret_cast<std::uintptr_t>(data());
        beginRange("callback", data(), start);
        const auto received = callback(input.data() + start, 1, chunk, &body);
        endRange(data());
        if (received != chunk || size() != start + chunk) {
            ok = false;
            break;
        }
        const bool moved = reinterpret_cast<std::uintptr_t>(data()) != old;
        const auto from = moved || size() == input.size() ? 0 : start;
        if (std::memcmp(data() + from, input.data() + from, size() - from) != 0) {
            ok = false;
            break;
        }
    }
#ifdef ROUTE4ME_REALLOC_RESPONSE
    std::free(body.memory);
#endif
    return ok;
}

bool controls(const Bytes& input)
{
    constexpr std::size_t prefix = 1024;
    auto* block = static_cast<char*>(std::malloc(prefix));
    auto* guard = static_cast<char*>(std::malloc(prefix));
    if (!block || !guard) return false;
    if (reinterpret_cast<std::uintptr_t>(guard) < reinterpret_cast<std::uintptr_t>(block))
        std::swap(block, guard);
    const auto gap = reinterpret_cast<std::uintptr_t>(guard) - reinterpret_cast<std::uintptr_t>(block);
    // Extending the lower block this far would overlap the still-live upper block.
    if (gap > 1024 * 1024) return false;
    std::memcpy(block, input.data(), prefix);
    *guard = 'G';
    beginRange("moved_control", block, prefix);
    auto* moved = static_cast<char*>(std::realloc(block, gap + prefix));
    endRange(moved);
    if (!moved || std::memcmp(moved, input.data(), prefix) != 0 || *guard != 'G') return false;
    std::free(moved);
    std::free(guard);

    constexpr std::size_t small = 37;
    block = static_cast<char*>(std::malloc(small));
    if (!block || malloc_usable_size(block) <= small) return false;
    std::memcpy(block, input.data(), small);
    beginRange("in_place_control", block, small);
    auto* grown = static_cast<char*>(std::realloc(block, small + 1));
    endRange(grown);
    if (!grown || std::memcmp(grown, input.data(), small) != 0) return false;
    std::free(grown);
    return true;
}
}

int main(int argc, char** argv)
{
    if (!RUNNING_ON_VALGRIND || argc != 2) return 1;
    Bytes body{};
    for (std::size_t i = 0; i < body.size(); ++i) body[i] = 'a' + (i * 11 + i / 97) % 26;
    std::memcpy(body.data(), "{\"value\":\"", 10);
    std::memcpy(body.data() + body.size() - 2, "\"}", 2);
    if (std::strcmp(argv[1], "controls") == 0) return controls(body) ? 0 : 1;
    if (std::strcmp(argv[1], "64") == 0) return callbacks(body, 64) ? 0 : 1;
    if (std::strcmp(argv[1], "1024") == 0) return callbacks(body, 1024) ? 0 : 1;
    return 1;
}
