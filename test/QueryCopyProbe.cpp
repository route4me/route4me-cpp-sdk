// Use the same pinned translation units as the response callback probes.
#include "route4me.cpp"
#include <array>
#include <cstdio>
#include <valgrind/valgrind.h>

namespace {
using Control = std::array<char, 257>;

[[gnu::noinline]] void queryCopyControl(const Control& input, Control& output)
{
    void* (*volatile copy)(void*, const void*, std::size_t) = std::memcpy;
    // Keep this attribution frame above the actual copy call.
    if (copy(output.data(), input.data(), input.size()) != output.data()) std::abort();
}

[[gnu::noinline]] std::string observedSdkQuery(CURL* curl, const Json::Value& options,
                                               const Control& input, Control& output)
{
    auto result = make_arg(curl, CRoute4Me::R4_API_HOST, options);
    queryCopyControl(input, output);
    return result;
}
}

int main(int argc, char** argv)
{
    if (!RUNNING_ON_VALGRIND || argc != 2) return 1;
    unsigned fields = 0;
    if (std::strcmp(argv[1], "17") == 0) fields = 16;
    else if (std::strcmp(argv[1], "257") == 0) fields = 256;
    else if (std::strcmp(argv[1], "1") != 0) return 1;

    Json::Value options(Json::objectValue);
    options["api_key"] = "test";
    options["empty"] = "";
    for (int i = 0; i < 16; ++i) options["ignored"].append(i);
    std::string expected = std::string(CRoute4Me::R4_API_HOST) + "?api_key=test";
    for (unsigned i = 0; i < fields; ++i) {
        char name[16];
        std::snprintf(name, sizeof(name), "k%03u", i);
        expected += '&';
        expected += name;
        switch (i % 3) {
        case 0: options[name] = "on road"; expected += "=on%20road"; break;
        case 1: options[name] = true; expected += "=1"; break;
        default: options[name] = 23; expected += "=23"; break;
        }
    }
    const Json::Value original(options);
    Control input{}, output{};
    for (unsigned i = 0; i < input.size(); ++i) input[i] = 'a' + i % 26;
    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) return 1;
    CURL* curl = curl_easy_init();
    if (!curl) { curl_global_cleanup(); return 1; }
    const auto url = observedSdkQuery(curl, options, input, output);
    curl_easy_cleanup(curl);
    curl_global_cleanup();
    if (output != input || url != expected || options != original) return 1;
    std::printf("%zu\n", url.size());
}
