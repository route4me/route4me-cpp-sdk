#include "route4me.h"
#include "SimulatedCurl.h"

#include <iostream>
#include <limits>
#include <stdexcept>

using namespace simulated_curl;
namespace {
bool throwSerialization = false, releasedAttachedForm = false;
unsigned writerCalls = 0, formReleases = 0;
struct SerializationFailure {};
class Client : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    using CRoute4Me::request; // Existing subclass source remains valid.
    Json::Value& previousResponse() { return m_json_resp; }
    bool stage() {
        curl_httppost* last = nullptr;
        int result = 0;
        CURL_IGNORE_DEPRECATION(result = curl_formadd(&formpost, &last,
            CURLFORM_COPYNAME, "fixture", CURLFORM_COPYCONTENTS, "value", CURLFORM_END);)
        return result == 0;
    }
    bool staged() const { return formpost != nullptr; }
};
class Addresses : public CAddressArray {
public:
    void set(const Json::Value& value) { m_list = value; }
    const Json::Value& value() const { return m_list; }
};
#define CHECK(condition) do { if (!(condition)) { \
    std::cerr << "Optimization body check failed at line " << __LINE__ << '\n'; return false; } } while (false)

bool check()
{
    Client sdk("fixture&key");
    Addresses addresses;
    Json::Value parameters(Json::objectValue), stops(Json::arrayValue);
    parameters["route_name"] = "caf\xc3\xa9";
    stops.append(Json::Value()); stops.append(false); stops.append(0);
    stops.append(Json::UInt64(std::numeric_limits<Json::UInt64>::max()));
    stops.append(std::string("x\0y", 3)); stops.append(Json::Value(Json::objectValue));
    stops.append(stops[4]); // Preserve duplicates, order and embedded NUL.
    parameters["nested"] = stops;
    addresses.set(stops);
    const std::string base = "https://www.route4me.com/api.v4/optimization_problem.php?api_key=fixture%26key";
    auto exact = [&](Json::Value& input, const std::string& suffix = "") {
        const Json::Value original(input), originalAddresses(addresses.value());
        Json::Value expected;
        expected["addresses"] = originalAddresses;
        expected["parameters"] = original;
        expected["parameters"].removeMember("directions");
        expected["parameters"].removeMember("optimized_callback_url");
        const auto wire = Json::FastWriter().write(expected);
        const auto before = transfers;
        return sdk.run_optimization(addresses, input) == 0 && transfers == before + 1 && detached() &&
            captured.method == "POST" && captured.url == base + suffix && captured.payload == wire &&
            captured.headers.empty() && !usedLegacyForm && !usedMime && addresses.value() == originalAddresses;
    };
    CHECK(exact(parameters) && parameters["route_name"] == "caf\xc3\xa9");
    for (const auto& shape : {Json::Value(), Json::Value(false), Json::Value(-0.0), Json::Value(1.25),
                             Json::Value(std::numeric_limits<double>::infinity()),
                             Json::Value("text"), Json::Value(Json::objectValue), stops}) {
        addresses.set(shape); CHECK(exact(parameters));
    }
    addresses.set(stops);
    parameters["directions"] = true;
    parameters["optimized_callback_url"] = "https://example.invalid/a?b=c&d=e";
    const auto original = parameters;
    CHECK(exact(parameters, "&directions=1&optimized_callback_url=https%3A%2F%2Fexample.invalid%2Fa%3Fb%3Dc%26d%3De") && parameters == original);
    parameters["directions"] = false; parameters["optimized_callback_url"] = "";
    CHECK(exact(parameters, "&directions=0"));
    parameters["directions"] = Json::Value(); parameters["optimized_callback_url"] = Json::Value();
    CHECK(exact(parameters));
    parameters.removeMember("directions"); parameters.removeMember("optimized_callback_url");
    response = R"({"route_name":"borrowed","child":{"route_name":"child"}})";
    CHECK(exact(parameters));
    CHECK(exact(sdk.previousResponse())); // Real root alias; response overwrite is allowed.
    CHECK(exact(sdk.previousResponse()["child"]));
    response = R"({"state":4})";
    CHECK(sdk.stage());
    auto before = transfers, releases = formReleases;
    CHECK(sdk.run_optimization(addresses, parameters) == 0 && transfers == before + 1 &&
          usedLegacyForm && captured.payload.empty() && !sdk.staged() && formReleases == releases + 1 && detached());
    CHECK(exact(parameters));
    CHECK(sdk.stage()); releases = formReleases; before = transfers;
    Json::Value invalid;
    CHECK(sdk.run_optimization(addresses, invalid) == CRoute4Me::ERR_SYNTAX &&
          sdk.staged() && formReleases == releases && transfers == before);
    CHECK(sdk.run_optimization(addresses, parameters) == 0 && formReleases == releases + 1);
    CHECK(sdk.stage()); releases = formReleases; before = transfers;
    parameters["optimized_callback_url"] = "escape-failure";
    const auto calls = writerCalls;
    throwSerialization = true;
    CHECK(sdk.run_optimization(addresses, parameters) == CRoute4Me::ERR_CURL &&
          transfers == before && writerCalls == calls && formReleases == releases + 1 && !sdk.staged());
    parameters.removeMember("optimized_callback_url");
    CHECK(sdk.stage()); releases = formReleases;
    bool caught = false;
    try { sdk.run_optimization(addresses, parameters); } catch (const SerializationFailure&) { caught = true; }
    throwSerialization = false;
    CHECK(caught && writerCalls == calls + 1 && transfers == before &&
          formReleases == releases + 1 && !sdk.staged() && detached());
    CHECK(exact(parameters));
    CHECK(sdk.stage()); releases = formReleases;
    transferResult = CURLE_RECV_ERROR;
    CHECK(sdk.run_optimization(addresses, parameters) == CRoute4Me::ERR_CURL_RESP &&
          formReleases == releases + 1 && !sdk.staged() && detached());
    transferResult = CURLE_OK;
    CHECK(exact(parameters) && !releasedAttachedForm && writerCalls > 0);
    return true;
}
}

// GNU/Itanium ABI with libstdc++'s C++11 string ABI, pinned in hosted CI.
extern "C" Json::String __real__ZN4Json10FastWriter5writeB5cxx11ERKNS_5ValueE(Json::FastWriter*, const Json::Value&);
extern "C" Json::String __wrap__ZN4Json10FastWriter5writeB5cxx11ERKNS_5ValueE(Json::FastWriter* writer, const Json::Value& value)
{
    ++writerCalls;
    if (throwSerialization) throw SerializationFailure{};
    return __real__ZN4Json10FastWriter5writeB5cxx11ERKNS_5ValueE(writer, value);
}
extern "C" void __real_curl_formfree(curl_httppost*);
extern "C" void __wrap_curl_formfree(curl_httppost* form)
{
    if (form) { ++formReleases; releasedAttachedForm |= attachedLegacyForm == form; }
    __real_curl_formfree(form);
}
int main()
{
    curl_global_init(CURL_GLOBAL_ALL);
    const bool ok = check();
    curl_global_cleanup();
    return ok ? 0 : 1;
}
