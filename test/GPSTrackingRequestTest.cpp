#include "CurlRequestCapture.h"

#include <algorithm>
#include <cstdarg>
#include <iostream>
#include <sstream>
#include <string_view>
#include <utility>
#include <curl/curl.h>
#include <route4me.h>

namespace {
CapturedRequest pending, captured;
curl_write_callback receiver = nullptr;
void* receiverData = nullptr;
std::string response = "{\"data\":[]}";
long status = 200;
CURLcode transferResult = CURLE_OK;
bool failInfo = false, failSetopt = false, rejectEscape = false, headerCallbackInstalled = false;
unsigned transfers = 0;
const std::string root = "https://api.route4me.com/api/track/";

bool detached() { return !receiver && !receiverData; }

bool matches(const std::string& path, const std::string& query, bool raw = false)
{
    const std::vector<std::string> headers = raw ? std::vector<std::string>{} :
        std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"};
    return captured.method == "GET" && captured.url == root + path + "?api_key=key%26value" + query &&
        captured.payload.empty() && captured.headers == headers && detached() && !headerCallbackInstalled;
}

Json::Value routeFilters()
{
    Json::Value filters(Json::objectValue);
    filters["route_id"] = "route /&+? caf\xc3\xa9";
    return filters;
}
const std::string routeQuery = "&route_id=route%20%2F%26%2B%3F%20caf%C3%A9";

bool checkExport(CRoute4Me& sdk)
{
    status = 200;
    Json::Value filters(Json::objectValue);
    filters["api_key"] = "unused";
    filters["member_id"] = Json::UInt64(18446744073709551615ULL);
    filters["format"] = "csv";
    filters["last_position"] = false;
    filters["tz"] = "A/B & C";
    const auto original = filters;
    response = std::string("A\0B\r\n", 5);
    const std::string url = "https://wh.route4me.com/modules/api/v5.0/tracking-history/export"
        "?api_key=key%26value&format=csv&last_position=false&member_id=18446744073709551615&tz=A%2FB%20%26%20C";
    if (sdk.export_tracking_history_v5(filters) != 0 || filters != original || captured.url != url ||
        captured.method != "GET" || !captured.payload.empty() || !captured.headers.empty() ||
        sdk.get_raw_resp() != response || !sdk.get_json_resp().isNull() || !detached()) return false;
    const auto before = transfers;
    filters["member_id"] = Json::Value(Json::arrayValue);
    if (sdk.export_tracking_history_v5(filters) != CRoute4Me::ERR_PARAM_TP ||
        sdk.export_tracking_history_v5(Json::Value()) != CRoute4Me::ERR_SYNTAX || transfers != before) return false;
    status = 403;
    response = "denied";
    if (sdk.export_tracking_history_v5(original) != CRoute4Me::ERR_HTTP || sdk.get_raw_resp() != response) return false;
    status = 200;
    response.clear();
    return sdk.export_tracking_history_v5(original) == 0 && sdk.get_raw_resp().empty() && detached();
}

bool checkRequests(CRoute4Me& sdk)
{
    auto filters = routeFilters();
    filters["api_key"] = Json::Value(Json::arrayValue);
    const auto initial = filters;
    if (sdk.get_device_location_history(filters) != 0 || filters != initial ||
        !matches("get_device_location.php", "&format=json" + routeQuery) ||
        !sdk.get_json_resp()["data"].isArray())
        return false;
    filters["member_id"] = Json::UInt64(5000000000ULL);
    filters["start_date"] = Json::Int64(-5000000000LL);
    filters["end_date"] = Json::UInt64(18446744073709551615ULL);
    filters["last_position"] = false;
    filters["time_period"] = "custom";
    const auto original = filters;
    response = "{\"data\":[{\"lt\":\"1.25\",\"lg\":\"-2.5\"}],\"extra\":null}";
    if (sdk.get_device_location_history(filters) != 0 || filters != original ||
        !matches("get_device_location.php", "&end_date=18446744073709551615&format=json&last_position=0&member_id=5000000000" +
                 routeQuery + "&start_date=-5000000000&time_period=custom") ||
        sdk.get_raw_resp() != response || sdk.get_json_resp()["data"][0]["lg"] != "-2.5" ||
        !sdk.get_json_resp().isMember("extra"))
        return false;
    filters.removeMember("end_date");
    filters["last_position"] = true;
    if (sdk.get_device_location_history(filters) != 0 ||
        !matches("get_device_location.php", "&format=json&last_position=1&member_id=5000000000" +
                 routeQuery + "&start_date=-5000000000&time_period=custom"))
        return false;
    for (const char* period : {"today", "yesterday", "thismonth", "7days", "14days", "30days", "60days", "90days", "all_time"}) {
        filters = routeFilters();
        filters["time_period"] = period;
        if (sdk.get_device_location_history(filters) != 0 ||
            !matches("get_device_location.php", "&format=json" + routeQuery + "&time_period=" + period))
            return false;
    }
    response = "[{\"member_data\":{\"member_id\":123},\"tracking\":{\"position_lng\":-2.5},\"from_cache\":true}]";
    if (sdk.get_user_locations() != 0 || !matches("view_user_locations.php", "") ||
        sdk.get_json_resp()[0]["member_data"]["member_id"] != 123 || sdk.get_raw_resp() != response)
        return false;
    for (const auto& item : {std::pair{"123", "123"}, std::pair{"user+name@example.test", "user%2Bname%40example.test"},
                             std::pair{"caf\xc3\xa9 /&?", "caf%C3%A9%20%2F%26%3F"}}) {
        if (sdk.search_user_locations(item.first) != 0 ||
            !matches("view_user_locations.php", "&query=" + std::string(item.second)))
            return false;
    }
    response = "[]";
    return sdk.get_user_locations() == 0 && sdk.get_json_resp().isArray() && sdk.get_json_resp().empty();
}

bool checkRaw(CRoute4Me& sdk)
{
    for (const auto& item : {std::pair{"xml", "<?xml version=\"1.0\"?>\r\n<history>Caf\xc3\xa9 &amp; depot</history>\r\n"},
                             std::pair{"csv", "name,lat,lng\r\n\"Caf\xc3\xa9, depot\",1.25,-2.5\r\n"},
                             std::pair{"txt", "  Caf\xc3\xa9\tdepot\r\n1.25 -2.5\n\n"},
                             std::pair{"json", " \r\n{ \"errors\": [\"raw content\"] }\n"}}) {
        auto filters = routeFilters();
        filters["format"] = item.first;
        const auto original = filters;
        response = item.second;
        if (sdk.get_device_location_history_raw(filters) != 0 || filters != original ||
            !matches("get_device_location.php", "&format=" + std::string(item.first) + routeQuery, true) ||
            sdk.get_raw_resp() != response || !sdk.get_json_resp().isNull())
            return false;
    }
    auto filters = routeFilters();
    response = std::string("first\0second\r\n", 14);
    if (sdk.get_device_location_history_raw(filters) != 0 || sdk.get_raw_resp() != response ||
        !matches("get_device_location.php", routeQuery, true) || !sdk.get_json_resp().isNull())
        return false;
    response.clear();
    for (long emptyStatus : {200L, 202L, 204L}) {
        status = emptyStatus;
        if (sdk.get_device_location_history_raw(filters) != 0 || !sdk.get_raw_resp().empty() || !sdk.get_json_resp().isNull())
            return false;
    }
    status = 200;
    return true;
}

#define CHECK_ROUTE_LOCATIONS(condition) do { if (!(condition)) { \
    std::cerr << "Route user locations line " << __LINE__ << ": " #condition "\n"; \
    return false; } } while (false)

bool checkRouteLocations(CRoute4Me& sdk)
{
    const char* routeId = "route /&+";
    const std::string page = R"({"b":{"member_data":{"active":false},"tracking":[{"route_id":"route /&+","n":2},{"route_id":"route /&+extra"},{"route_id":"Route /&+"},{"route_id":"route /&+\u0000tail"},{"route_id":"route /&+","n":2}]},"z":null,"c":{"tracking":null},"a":{"extra":null,"enabled":true,"tracking":{"route_id":"route /&+","n":1}}})";
    Json::Value selected, next, full;
    Json::CharReaderBuilder reader;
    std::istringstream input(page);
    std::string errors;
    CHECK_ROUTE_LOCATIONS(Json::parseFromStream(reader, input, &full, &errors));
    status = 200;
    response = page;
    auto before = transfers;
    CHECK_ROUTE_LOCATIONS(sdk.get_user_locations_for_route(routeId, selected) == 0 &&
        transfers == before + 1 && matches("view_user_locations.php", "") && sdk.get_raw_resp() == page);
    Json::Value expected(Json::arrayValue), first(full["a"]), second(full["b"]);
    first["tracking"] = Json::Value(Json::arrayValue);
    first["tracking"].append(full["a"]["tracking"]);
    second["tracking"] = Json::Value(Json::arrayValue);
    second["tracking"].append(full["b"]["tracking"][0]);
    second["tracking"].append(full["b"]["tracking"][4]);
    expected.append(first); expected.append(second);
    CHECK_ROUTE_LOCATIONS(selected == expected && sdk.get_json_resp() == full);
    const char* borrowed = sdk.get_json_resp()["a"]["tracking"]["route_id"].asCString();
    response = R"([{"tracking":{"route_id":"route /&+","n":5}},null,{"tracking":[null,{"route_id":"route /&+","n":4}]}])";
    before = transfers;
    CHECK_ROUTE_LOCATIONS(sdk.get_user_locations_for_route(borrowed, next) == 0 && transfers == before + 1 &&
        matches("view_user_locations.php", "") && next.size() == 2 && selected == expected &&
        next[0]["tracking"][0]["n"] == 5 && next[1]["tracking"][0]["n"] == 4);
    for (const char* empty : {"null", "{}", "[]", "[null,{}, {\"tracking\":[null,{}, {\"route_id\":null}]}]"}) {
        response = empty; next = "stale"; before = transfers;
        CHECK_ROUTE_LOCATIONS(sdk.get_user_locations_for_route(routeId, next) == 0 && transfers == before + 1 &&
            next.isArray() && next.empty() && matches("view_user_locations.php", "") && sdk.get_raw_resp() == response);
    }
    for (const char* bad : {"not JSON", "true", "[true]", "{\"a\":1}", "[{\"tracking\":1}]",
            "[{\"tracking\":[false]}]", "[{\"tracking\":{\"route_id\":\"route /&+\"}},{\"tracking\":{\"route_id\":42}}]"}) {
        response = bad; next = true; before = transfers;
        CHECK_ROUTE_LOCATIONS(sdk.get_user_locations_for_route(routeId, next) == CRoute4Me::ERR_JSON &&
            transfers == before + 1 && next.isNull() && matches("view_user_locations.php", ""));
    }
    response = R"({"errors":["denied"]})"; next = true; before = transfers;
    CHECK_ROUTE_LOCATIONS(sdk.get_user_locations_for_route(routeId, next) == CRoute4Me::ERR_API &&
        transfers == before + 1 && next.isNull() && sdk.get_raw_resp() == response);
    response = "[]";
    for (long http : {201L, 503L}) {
        status = http; next = true; before = transfers;
        CHECK_ROUTE_LOCATIONS(sdk.get_user_locations_for_route(routeId, next) == CRoute4Me::ERR_HTTP &&
            transfers == before + 1 && next.isNull() && detached());
    }
    status = 200; transferResult = CURLE_RECV_ERROR; next = true; before = transfers;
    const bool failed = sdk.get_user_locations_for_route(routeId, next) == CRoute4Me::ERR_CURL_RESP &&
        transfers == before + 1 && next.isNull() && detached();
    transferResult = CURLE_OK;
    CHECK_ROUTE_LOCATIONS(failed);
    for (const char* invalid : {static_cast<const char*>(nullptr), ""}) {
        next = true; before = transfers;
        CHECK_ROUTE_LOCATIONS(sdk.get_user_locations_for_route(invalid, next) == CRoute4Me::ERR_PARAM &&
            transfers == before && next.isNull());
    }
    CRoute4Me noKey(""); next = true; before = transfers;
    CHECK_ROUTE_LOCATIONS(noKey.get_user_locations_for_route(routeId, next) == CRoute4Me::ERR_PARAM &&
        transfers == before && next.isNull());
    CHECK_ROUTE_LOCATIONS(sdk.get_user_locations_for_route(routeId, next) == 0 && next.isArray() && next.empty() &&
        matches("view_user_locations.php", "") && selected == expected);
    CHECK_ROUTE_LOCATIONS(sdk.get_user_locations() == 0 && matches("view_user_locations.php", ""));
    return true;
}
#undef CHECK_ROUTE_LOCATIONS

template<class Call>
bool rejects(Call call, CRoute4Me& sdk, int code)
{
    const auto before = transfers;
    return call() == code && sdk.get_err_code() == code && !sdk.get_err_msg().empty() && transfers == before;
}

bool checkValidation(CRoute4Me& sdk)
{
    for (bool raw : {false, true}) {
        auto call = [&](const Json::Value& filters) {
            return raw ? sdk.get_device_location_history_raw(filters) : sdk.get_device_location_history(filters);
        };
        for (const auto& value : {Json::Value(), Json::Value("text"), Json::Value(Json::arrayValue)})
            if (!rejects([&] { return call(value); }, sdk, CRoute4Me::ERR_SYNTAX))
                return false;
        if (!rejects([&] { return call(Json::Value(Json::objectValue)); }, sdk, CRoute4Me::ERR_PARAM))
            return false;
        for (const char* name : {"route_id", "format", "time_period", "last_position", "member_id", "start_date", "end_date"}) {
            auto filters = routeFilters();
            filters[name] = Json::Value();
            const auto original = filters;
            if (!rejects([&] { return call(filters); }, sdk, CRoute4Me::ERR_PARAM_TP) || filters != original)
                return false;
            filters[name] = Json::Value(Json::arrayValue);
            if (!rejects([&] { return call(filters); }, sdk, CRoute4Me::ERR_PARAM_TP))
                return false;
        }
        for (const char* name : {"member_id", "start_date", "end_date"}) {
            auto filters = routeFilters();
            for (const auto& value : {Json::Value("1"), Json::Value(true), Json::Value(1.5)}) {
                filters[name] = value;
                if (!rejects([&] { return call(filters); }, sdk, CRoute4Me::ERR_PARAM_TP))
                    return false;
            }
        }
        for (const char* name : {"route_id", "format", "time_period"}) {
            auto filters = routeFilters();
            filters[name] = "";
            if (!rejects([&] { return call(filters); }, sdk, CRoute4Me::ERR_PARAM))
                return false;
        }
        auto filters = routeFilters();
        filters["format"] = raw ? "html" : "csv";
        if (!rejects([&] { return call(filters); }, sdk, CRoute4Me::ERR_PARAM))
            return false;
        filters = routeFilters();
        filters["unknown"] = "unsupported";
        if (!rejects([&] { return call(filters); }, sdk, CRoute4Me::ERR_PARAM))
            return false;
        filters = routeFilters();
        filters["route_id"] = "escape-failure";
        rejectEscape = true;
        const bool rejected = rejects([&] { return call(filters); }, sdk, CRoute4Me::ERR_CURL);
        rejectEscape = false;
        if (!rejected || !sdk.get_raw_resp().empty() || !sdk.get_json_resp().isNull())
            return false;
    }
    for (const char* query : {static_cast<const char*>(nullptr), ""})
        if (!rejects([&] { return sdk.search_user_locations(query); }, sdk, CRoute4Me::ERR_PARAM))
            return false;
    return true;
}

bool checkErrorsAndReuse(CRoute4Me& sdk)
{
    for (int operation = 0; operation < 4; ++operation) {
        const bool raw = operation == 1;
        auto call = [&] {
            if (operation == 0) return sdk.get_device_location_history(routeFilters());
            if (raw) return sdk.get_device_location_history_raw(routeFilters());
            return operation == 2 ? sdk.get_user_locations() : sdk.search_user_locations("sample");
        };
        for (long failure : {302L, 403L, 404L, 500L}) {
            status = failure;
            response = "<error>denied</error>";
            if (call() != CRoute4Me::ERR_HTTP || sdk.get_raw_resp() != response || !sdk.get_json_resp().isNull() || !detached())
                return false;
        }
        status = 200;
        if (!raw) {
            for (const char* invalid : {"not JSON", "{} trailing", "{\"data\":[],\"data\":[1]}", "{/*comment*/}"}) {
                response = invalid;
                if (call() != CRoute4Me::ERR_JSON || !sdk.get_json_resp().isNull())
                    return false;
            }
            response.clear();
            if (call() != CRoute4Me::ERR_CURL_EMPTY)
                return false;
            response = "{\"errors\":[\"denied\"]}";
            if (call() != CRoute4Me::ERR_API || sdk.get_json_resp()["errors"][0] != "denied")
                return false;
        }
        response = "{\"data\":[]}";
        transferResult = CURLE_RECV_ERROR;
        const bool transferFailed = call() == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty() && detached();
        transferResult = CURLE_OK;
        failInfo = true;
        const bool infoFailed = call() == CRoute4Me::ERR_CURL_RESP && sdk.get_json_resp().isNull() && detached();
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        const bool setupFailed = call() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached();
        failSetopt = false;
        if (!transferFailed || !infoFailed || !setupFailed || call() != 0 || !detached())
            return false;
    }
    status = 503;
    response = "{\"legacy\":true}";
    if (sdk.get_device_location("legacy", 1, 2, "custom") != 0 || sdk.get_json_resp()["legacy"] != true ||
        captured.url != "https://www.route4me.com/api/track/get_device_location.php?api_key=key%26value&end_date=2&format=json&last_position=0&route_id=legacy&start_date=1&time_period=custom" ||
        !captured.headers.empty())
        return false;
    if (sdk.asset_tracking("tracking") != 0 ||
        captured.url != "https://route4me.com/api.v4/status.php?api_key=key%26value&tracking=tracking")
        return false;
    response = "<history />";
    status = 200;
    if (sdk.get_device_location("legacy", 1, 2, "custom", false, "xml") != CRoute4Me::ERR_JSON)
        return false;
    return sdk.get_device_location_history_raw(routeFilters()) == 0 && sdk.get_raw_resp() == response &&
        sdk.get_json_resp().isNull() && matches("get_device_location.php", routeQuery, true);
}
}

extern "C" void __real_curl_easy_reset(CURL*);
extern "C" void __wrap_curl_easy_reset(CURL* handle)
{
    pending = {};
    receiver = nullptr;
    receiverData = nullptr;
    __real_curl_easy_reset(handle);
}

extern "C" CURLcode __wrap_curl_easy_setopt(CURL*, CURLoption option, ...)
{
    if (failSetopt && option == CURLOPT_URL)
        return CURLE_OUT_OF_MEMORY;
    va_list args;
    va_start(args, option);
    if (option == CURLOPT_URL)
        pending.url = va_arg(args, const char*);
    else if (option == CURLOPT_CUSTOMREQUEST)
        pending.method = va_arg(args, const char*);
    else if (option == CURLOPT_HTTPGET && va_arg(args, long))
        pending.method = "GET";
    else if (option == CURLOPT_POST && va_arg(args, long))
        pending.method = "POST";
    else if (option == CURLOPT_POSTFIELDS) {
        pending.payload = va_arg(args, const char*);
        pending.method = "POST";
    } else if (option == CURLOPT_WRITEFUNCTION)
        receiver = va_arg(args, curl_write_callback);
    else if (option == CURLOPT_WRITEDATA)
        receiverData = va_arg(args, void*);
    else if (option == CURLOPT_HEADERFUNCTION)
        headerCallbackInstalled = true;
    else if (option == CURLOPT_HTTPHEADER) {
        pending.headers.clear();
        for (auto* header = va_arg(args, curl_slist*); header; header = header->next)
            pending.headers.emplace_back(header->data);
    }
    va_end(args);
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_perform(CURL*)
{
    ++transfers;
    captured = pending;
    if (transferResult != CURLE_OK)
        return transferResult;
    if (!receiver || !receiverData)
        return CURLE_FAILED_INIT;
    // Deliver multiple chunks, including embedded NUL bytes, as libcurl does.
    for (size_t offset = 0; offset < response.size();) {
        const size_t count = std::min<size_t>(7, response.size() - offset);
        if (receiver(response.data() + offset, 1, count, receiverData) != count)
            return CURLE_WRITE_ERROR;
        offset += count;
    }
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_getinfo(CURL*, CURLINFO info, ...)
{
    if (failInfo || info != CURLINFO_RESPONSE_CODE)
        return CURLE_BAD_FUNCTION_ARGUMENT;
    va_list args;
    va_start(args, info);
    *va_arg(args, long*) = status;
    va_end(args);
    return CURLE_OK;
}

extern "C" char* __real_curl_easy_escape(CURL*, const char*, int);
extern "C" char* __wrap_curl_easy_escape(CURL* handle, const char* text, int length)
{
    if (rejectEscape && std::string_view(text, length) == "escape-failure")
        return nullptr;
    return __real_curl_easy_escape(handle, text, length);
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = checkRequests(sdk) && checkRaw(sdk) && checkValidation(sdk) && checkErrorsAndReuse(sdk) && checkExport(sdk) &&
            checkRouteLocations(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "GPS history and user location request, response or compatibility check failed\n";
    return passed ? 0 : 1;
}
