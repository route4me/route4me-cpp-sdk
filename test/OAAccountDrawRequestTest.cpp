#include "SimulatedCurl.h"
#include <iostream>
#include <limits>
#include <utility>
#include <route4me.h>

namespace {
using namespace simulated_curl;
using Fields = std::vector<std::pair<std::string, std::string>>;
Fields fields;
std::string fieldName;
curl_mimepart* namedPart = nullptr;
#define CHECK(expr) do { if (!(expr)) { std::cerr << "OA draw check failed at line " << __LINE__ << '\n'; return false; } } while (false)

struct Operation {
    const char* path;
    int (CRoute4Me::*call)(Json::Int64, Json::Int64, Json::Int64);
};
const Operation operations[] = {
    {"participants/plain", &CRoute4Me::draw_oa_plain_participants},
    {"telematics-connections", &CRoute4Me::draw_oa_telematics_connections}
};

int draw(CRoute4Me& sdk, const Operation& operation, Json::Int64 start, Json::Int64 length, Json::Int64 drawNumber)
{
    fields.clear();
    return (sdk.*operation.call)(start, length, drawNumber);
}

bool matches(const Operation& operation, const Fields& expected)
{
    CHECK(captured.url == std::string("https://oa.route4me.com/api/v1/user/") + operation.path + "?api_key=key%26value");
    CHECK(captured.method == "POST" && captured.payload.empty() && usedMime && fields == expected);
    CHECK(captured.headers == std::vector<std::string>{"Accept: application/json"});
    return !usedVerbose && !usedHeaderCallback && detached();
}

bool requests(CRoute4Me& sdk)
{
    const auto minimum = std::numeric_limits<Json::Int64>::min();
    const auto maximum = std::numeric_limits<Json::Int64>::max();
    CRoute4Me noKey("");
    for (const auto& operation : operations) {
        response = R"({"data":[{"id":"001"},{"id":"001"}],"recordsTotal":18446744073709551615,"recordsFiltered":-9223372036854775808,"draw":0,"metadata":{"extra":null}})";
        auto before = transfers;
        CHECK(draw(sdk, operation, minimum, maximum, 0) == 0 && transfers == before + 1);
        CHECK(matches(operation, {{"start","-9223372036854775808"}, {"length","9223372036854775807"}, {"draw","0"}}));
        const auto& reply = sdk.get_json_resp();
        CHECK(sdk.get_raw_resp() == response && reply["data"].size() == 2 && reply["data"][0] == reply["data"][1]);
        CHECK(reply["recordsTotal"].asUInt64() == std::numeric_limits<Json::UInt64>::max());
        CHECK(reply["recordsFiltered"].asInt64() == minimum && reply["draw"] == 0 && reply["metadata"].isMember("extra"));
        response = R"({"data":[]})";
        CHECK(draw(sdk, operation, 0, -1, maximum) == 0);
        CHECK(matches(operation, {{"start","0"}, {"length","-1"}, {"draw","9223372036854775807"}}));
        CHECK(sdk.get_json_resp()["data"].empty() && !sdk.get_json_resp().isMember("recordsTotal"));
        before = transfers;
        CHECK(draw(noKey, operation, 0, 0, 0) == CRoute4Me::ERR_PARAM && transfers == before);
        CHECK(noKey.get_json_resp().isNull() && noKey.get_raw_resp().empty());
    }
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    const auto& operation = operations[0];
    for (const char* field : {"recordsTotal", "recordsFiltered", "draw"}) {
        for (const char* wrong : {"null", "false", "1.0", "\"1\"", "[]"}) {
            response = std::string("{\"data\":[],\"") + field + "\":" + wrong + "}";
            CHECK(draw(sdk, operation, 0, 1, 2) == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response);
        }
    }
    struct Failure { long http; const char* body; int error; };
    for (const auto& failure : {Failure{403, "denied", CRoute4Me::ERR_HTTP},
            Failure{200, "{}", CRoute4Me::ERR_JSON}, Failure{200, "{\"data\":{}}", CRoute4Me::ERR_JSON},
            Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
        status = failure.http; response = failure.body;
        const auto before = transfers;
        CHECK(draw(sdk, operation, 0, 1, 2) == failure.error && transfers == before + 1);
        CHECK(sdk.get_raw_resp() == response && matches(operation, {{"start","0"}, {"length","1"}, {"draw","2"}}));
    }
    status = 200; response = "{}"; fields.clear();
    CHECK(sdk.share_routes("route", "offline@example.invalid") == 0 && usedMime && usedVerbose && detached());
    CHECK(captured.headers.empty() && fields == (Fields{{"recipient_email", "offline@example.invalid"}}));
    response = R"({"data":[]})";
    return draw(sdk, operations[1], 0, 0, 0) == 0 && matches(operations[1], {{"start","0"}, {"length","0"}, {"draw","0"}});
}
}

extern "C" CURLcode __real_curl_mime_name(curl_mimepart*, const char*);
extern "C" CURLcode __wrap_curl_mime_name(curl_mimepart* part, const char* name)
{
    namedPart = part;
    fieldName = name;
    return __real_curl_mime_name(part, name);
}

extern "C" CURLcode __real_curl_mime_data(curl_mimepart*, const char*, size_t);
extern "C" CURLcode __wrap_curl_mime_data(curl_mimepart* part, const char* value, size_t size)
{
    if (part != namedPart || !value) return CURLE_BAD_FUNCTION_ARGUMENT;
    fields.emplace_back(fieldName, size == CURL_ZERO_TERMINATED ? std::string(value) : std::string(value, size));
    return __real_curl_mime_data(part, value, size);
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value", true);
        passed = requests(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
