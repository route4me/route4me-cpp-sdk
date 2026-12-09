#include "SimulatedCurl.h"
#include <route4me.h>

#include <algorithm>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
enum class Mode { strict, scalar, job, legacy };
const char* case_name = "setup";
Mode current_mode = Mode::strict;
const std::string* source = nullptr;
bool interrupt_transfer = false, attached_during_delivery = false;
std::size_t delivered = 0;

bool check(bool condition, int line)
{
    if (!condition) std::cerr << "Parsing compatibility: " << case_name << ", mode "
                             << static_cast<int>(current_mode) << ", line " << line << '\n';
    return condition;
}
#define CHECK(condition) do { if (!check((condition), __LINE__)) return false; } while (false)

class Client : public CRoute4Me {
public:
    Client() : CRoute4Me("parsing-dummy-key") {}
    const std::string& raw() const { return m_raw_resp; }
    void overwrite_raw() { std::fill(m_raw_resp.begin(), m_raw_resp.end(), '#'); }
};

CURLcode deliver(curl_write_callback receiver, void* context)
{
    // The SDK must copy transport bytes before this temporary buffer is reused.
    char chunk[37];
    for (std::size_t offset = 0; offset < source->size();) {
        const auto count = std::min(sizeof(chunk), source->size() - offset);
        std::memcpy(chunk, source->data() + offset, count);
        attached_during_delivery |= !simulated_curl::detached();
        const auto accepted = receiver(chunk, 1, count, context);
        std::fill_n(chunk, sizeof(chunk), '!');
        if (accepted != count) return CURLE_WRITE_ERROR;
        delivered += accepted;
        offset += count;
        if (interrupt_transfer) return CURLE_RECV_ERROR;
    }
    return CURLE_OK;
}

struct Expected {
    int code = 0;
    std::string message;
    Json::Value json;
};

Expected reference(Mode mode, const std::string& bytes, const std::string& previous_message,
                   long status, bool interrupted)
{
    Expected result;
    result.message = previous_message; // Successful requests retain the last error message.
    if (interrupted) {
        result.code = CRoute4Me::ERR_CURL_RESP;
        result.message = curl_easy_strerror(CURLE_RECV_ERROR);
        return result;
    }
    if (mode != Mode::legacy && (status < 200 || status >= 300)) {
        result.code = CRoute4Me::ERR_HTTP;
        result.message = "HTTP status " + std::to_string(status);
        return result;
    }
    if (bytes.empty() && !(mode == Mode::job && status == 202)) {
        result.code = CRoute4Me::ERR_CURL_EMPTY;
        result.message = "empty http response";
        return result;
    }
    Json::Value data;
    bool parsed = true;
    if (mode == Mode::legacy) {
        Json::Reader reader;
        parsed = reader.parse(bytes, data, false);
        if (!parsed) result.message = "json parse error(s):\n" + reader.getFormattedErrorMessages();
    } else if (!bytes.empty()) {
        // Deliberately retain the original stream parser as the independent oracle.
        Json::CharReaderBuilder builder;
        builder["failIfExtra"] = true;
        if (mode != Mode::job) Json::CharReaderBuilder::strictMode(&builder.settings_);
        if (mode == Mode::scalar) builder["strictRoot"] = false;
        std::istringstream input(bytes);
        std::string errors;
        parsed = Json::parseFromStream(builder, input, &data, &errors);
        if (!parsed) result.message = mode == Mode::job ? "invalid JSON job response" : "invalid JSON response";
    }
    if (!parsed) {
        result.code = CRoute4Me::ERR_JSON;
        return result;
    }
    if (data.isObject() && data.isMember("errors")) {
        result.code = CRoute4Me::ERR_API;
        result.json = data;
        result.message = mode == Mode::legacy
            ? "route4me api errors:\n" + Json::StyledWriter().write(data["errors"])
            : (mode == Mode::job ? "route4me API errors in job response" : "route4me API errors in response");
        return result;
    }
    if (mode == Mode::job) {
        result.json["status"] = static_cast<int>(status);
        result.json["jobId"] = "synthetic-job";
        result.json["location"] = "/synthetic/job";
        result.json["data"] = data;
    } else result.json = data;
    return result;
}

int invoke(Client& client, Mode mode)
{
    if (mode == Mode::strict) return client.get_routes_web_v5();
    if (mode == Mode::scalar) return client.get_device_tracking_history_v5("vehicle");
    if (mode == Mode::legacy) return client.get_subusers();
    Json::Value ids(Json::arrayValue);
    ids.append("vehicle");
    return client.bulk_activate_vehicles(ids);
}

bool verify(Client& client, Mode mode, const std::string& bytes, long status = 200,
            bool interrupted = false)
{
    using namespace simulated_curl;
    current_mode = mode;
    const auto expected = reference(mode, bytes, client.get_err_msg(), status, interrupted);
    source = &bytes;
    interrupt_transfer = interrupted;
    attached_during_delivery = false;
    delivered = 0;
    simulated_curl::status = status;
    responseHeaders = "HTTP/1.1 200 OK\r\nx-job-id: synthetic-job\r\nlocation: /synthetic/job\r\n\r\n";
    streamResponse = deliver;
    const auto before = transfers;
    const int result = invoke(client, mode);
    streamResponse = nullptr;
    source = nullptr;
    CHECK(transfers == before + 1 && detached());
    CHECK(bytes.empty() || attached_during_delivery);
    CHECK(interrupted ? delivered == std::min<std::size_t>(37, bytes.size()) : delivered == bytes.size());
    CHECK(result == expected.code && client.get_err_code() == expected.code);
    CHECK(client.get_err_msg() == expected.message);
    CHECK(client.raw() == (interrupted ? std::string() : bytes));
    const Json::Value& borrowed = client.get_json_resp();
    CHECK(borrowed == expected.json);
    client.overwrite_raw();
    // Values and object keys must not borrow either transport or SDK raw storage.
    CHECK(borrowed == expected.json);
    return true;
}

bool exercise(Client& client, Mode mode, const std::string& bytes, long status = 200,
              bool interrupted = false)
{
    CHECK(verify(client, mode, bytes, status, interrupted));
    const Json::Value saved(client.get_json_resp());
    const Json::Value expected(saved);
    CHECK(verify(client, mode, R"({"recovered-key-with-owned-storage":"recovered-value-with-owned-storage"})"));
    CHECK(saved == expected);
    return true;
}

bool run()
{
    struct Case { const char* name; std::string bytes; };
    const std::vector<Case> cases = {
        {"object", "{}"}, {"array", R"([{"key":"value"},null,1])"},
        {"string", R"("scalar string")"}, {"number", "42"}, {"boolean", "true"}, {"null", "null"},
        {"owned strings", R"({"long-key-with-owned-storage":"long-value-with-owned-storage","nul\u0000key":"value\u0000tail","utf8":"caf)" "\xc3\xa9" R"("})"},
        {"raw quoted NUL", std::string("{\"key\":\"a") + '\0' + "b\"}"},
        {"trailing NUL", std::string("{}") + '\0'},
        {"NUL before garbage", std::string("{}") + '\0' + "garbage"},
        {"trailing bytes", "{}garbage"}, {"multiple roots", "{} {}"},
        {"duplicate keys", R"({"key":1,"key":2})"},
        {"comments", "{/* comment */\"key\":1}// trailing comment"},
        {"trailing comma", R"({"key":1,})"}, {"malformed", R"({"key":)"},
        {"API error", R"({"errors":["synthetic error"]})"},
        {"large string", R"({"large-owned-key":")" + std::string(65536, 'x') + R"("})"}
    };
    Client client;
    for (Mode mode : {Mode::strict, Mode::scalar, Mode::job, Mode::legacy}) {
        for (const auto& test : cases) {
            case_name = test.name;
            CHECK(exercise(client, mode, test.bytes));
        }
    }
    case_name = "HTTP failure";
    CHECK(exercise(client, Mode::strict, R"({"data":[]})", 503));
    case_name = "empty response";
    CHECK(exercise(client, Mode::strict, ""));
    case_name = "interrupted response";
    CHECK(exercise(client, Mode::strict, std::string(193, ' ') + "{}", 200, true));
    case_name = "empty queued job";
    CHECK(exercise(client, Mode::job, "", 202));
    return true;
}
} // namespace

int main()
{
    CRoute4Me::init();
    bool passed = false;
    try { passed = run(); }
    catch (...) { std::cerr << "Unexpected exception in parsing compatibility checks\n"; }
    simulated_curl::streamResponse = nullptr;
    CRoute4Me::cleanup();
    return passed && simulated_curl::detached() ? 0 : 1;
}
