#include "SimulatedCurl.h"

#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
const std::string route = "https://www.route4me.com/api.v4/route.php";
const std::string address = "https://www.route4me.com/api.v4/address.php";
const std::string resequence = "https://api.route4me.com/api.v3/route/reoptimize_2.php";

bool matches(const char* method, const std::string& url, const Json::Value& body = Json::Value(), bool json = true)
{
    const std::vector<std::string> headers = json
        ? std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}
        : std::vector<std::string>{};
    if (captured.method != method || captured.url != url || captured.headers != headers || !detached())
        return false;
    if (body.isNull()) return captured.payload.empty();
    Json::Value parsed;
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::istringstream input(captured.payload);
    std::string errors;
    return Json::parseFromStream(reader, input, &parsed, &errors) && parsed == body;
}

bool requests(CRoute4Me& sdk)
{
    Json::Value data(Json::objectValue), options(Json::objectValue);
    data["parameters"]["route_name"] = "Caf\xc3\xa9 route";
    data["addresses"][0]["route_destination_id"] = Json::UInt64(18446744073709551615ULL);
    data["addresses"][0]["sequence_no"] = 2;
    data["addresses"].append(data["addresses"][0]);
    data["extension"] = Json::Value();
    data["api_key"] = "body value";
    options["reoptimize"] = true;
    options["remaining"] = false;
    options["route_id"] = Json::Value(Json::arrayValue);
    options["api_key"] = Json::Value();
    options["extension"] = Json::UInt64(18446744073709551615ULL);
    options["scientific"] = 1e20;
    options["a&b"] = "x=y";
    const auto originalData = data, originalOptions = options;
    response = "{\"route_id\":\"r\",\"extension\":null}";
    auto before = transfers;
    if (sdk.update_route("route /&+?", data, options) != 0 || transfers != before + 1 ||
        data != originalData || options != originalOptions || !matches("PUT", route +
        "?a%26b=x%3Dy&api_key=key%26value&extension=18446744073709551615&remaining=0&reoptimize=1&route_id=route%20%2F%26%2B%3F&scientific=1e%2B20", data) ||
        sdk.get_json_resp()["route_id"] != "r" || sdk.get_raw_resp() != response)
        return false;

    Json::Value destination(Json::objectValue);
    destination["alias"] = "Updated stop";
    destination["custom_fields"]["Customer"] = "Caf\xc3\xa9";
    destination["custom_fields"]["Empty"] = "";
    destination["extension"]["optional"] = Json::Value();
    destination["extension"]["items"].append(7);
    destination["extension"]["items"].append(7);
    destination["route_destination_id"] = Json::UInt64(18446744073709551615ULL);
    const auto originalDestination = destination;
    response = "{\"route_destination_id\":5000000000,\"custom_fields\":{\"Customer\":\"saved\"}}";
    if (sdk.update_address("route /&+?", "5000000000", destination) != 0 ||
        destination != originalDestination || !matches("PUT", address +
        "?api_key=key%26value&route_destination_id=5000000000&route_id=route%20%2F%26%2B%3F", destination) ||
        sdk.get_json_resp()["custom_fields"]["Customer"] != "saved")
        return false;

    response = "{\"status\":true}";
    if (sdk.resequence_route("route /&+?", "TimeWithTraffic") != 0 || !matches("GET", resequence +
        "?api_key=key%26value&disable_optimization=0&optimize=TimeWithTraffic&route_id=route%20%2F%26%2B%3F"))
        return false;
    if (sdk.resequence_route("r", "custom & criteria", true) != 0 || !matches("GET", resequence +
        "?api_key=key%26value&disable_optimization=1&optimize=custom%20%26%20criteria&route_id=r"))
        return false;
    const Json::Value object(Json::objectValue);
    return sdk.update_route("r", object, object) == 0 &&
        matches("PUT", route + "?api_key=key%26value&route_id=r", object) &&
        sdk.update_address("r", "d", object) == 0 &&
        matches("PUT", address + "?api_key=key%26value&route_destination_id=d&route_id=r", object);
}

bool existingOperations(CRoute4Me& sdk)
{
    // Canonical GET variants use the existing interfaces, not POST route creation.
    response = R"({"route_id":"r","directions":[{"text":"Turn"}],"path":"opaque compressed path"})";
    if (sdk.get_route_directions("r /&", 1) != 0 || !matches("GET", route +
        "?api_key=key%26value&directions=1&route_id=r%20%2F%26", Json::Value(), false)) return false;
    if (sdk.get_route_path_points("r /&", "Points") != 0 || !matches("GET", route +
        "?api_key=key%26value&route_id=r%20%2F%26&route_path_output=Points", Json::Value(), false)) return false;
    Json::Value compressed;
    compressed["route_id"] = "r /&";
    compressed["route_path_output"] = "Points";
    compressed["compress_path_points"] = 1;
    if (sdk.get_route(compressed) != 0 || !matches("GET", route +
        "?api_key=key%26value&compress_path_points=1&route_id=r%20%2F%26&route_path_output=Points", Json::Value(), false) ||
        sdk.get_raw_resp() != response || sdk.get_json_resp()["path"] != "opaque compressed path") return false;
    response = R"({"street":"retained"})";
    if (sdk.get_street_address(121) != 0 || !matches("GET",
        "https://rapid.route4me.com/street_data/121/?api_key=key%26value", Json::Value(), false)) return false;
    Json::Value recompute, recomputeQuery;
    recompute["parameters"]["member_id"] = Json::Int64(5000000000LL);
    recomputeQuery["recompute_directions"] = 1;
    const auto originalRecompute = recompute, originalQuery = recomputeQuery;
    response = R"({"route_id":"r","directions":[{"text":"Recomputed"}]})";
    if (sdk.update_route("r /&", recompute, recomputeQuery) != 0 || recompute != originalRecompute ||
        recomputeQuery != originalQuery || !matches("PUT", route +
        "?api_key=key%26value&recompute_directions=1&route_id=r%20%2F%26", recompute)) return false;
    Json::Value addressBody;
    addressBody["parameters"]["route_name"] = "Kept";
    addressBody["addresses"][0]["route_destination_id"] = Json::Int64(5000000000LL);
    addressBody["addresses"][0]["sequence_no"] = 2;
    const auto originalAddressBody = addressBody;
    if (sdk.update_address("r /&", "5000000000", addressBody) != 0 || addressBody != originalAddressBody ||
        !matches("PUT", address + "?api_key=key%26value&route_destination_id=5000000000&route_id=r%20%2F%26", addressBody)) return false;

    const auto statusUrl = address + "?api_key=key%26value&route_destination_id=stop%2F7&route_id=r%20%2F%26";
    Json::Value expectedResponse;
    expectedResponse["extension"]["labels"].append("retained");
    response = R"({"extension":{"labels":["retained"]}})";
    for (bool departed : {true, false}) {
        Json::Value flags(Json::objectValue);
        flags["is_visited"] = true;
        flags["is_departed"] = departed;
        const auto originalFlags = flags;
        const auto before = transfers;
        if (sdk.update_address("r /&", "stop/7", flags) != 0 || transfers != before + 1 ||
            flags != originalFlags || !matches("PUT", statusUrl, originalFlags) ||
            sdk.get_json_resp() != expectedResponse || sdk.get_raw_resp() != response) return false;
    }

    response = "{\"route_id\":\"r\",\"tracking_history\":[]}";
    Json::Value query(Json::objectValue);
    query["route_id"] = "r /&";
    query["device_tracking_history"] = 1;
    if (sdk.get_route(query) != 0 || !matches("GET", route +
        "?api_key=key%26value&device_tracking_history=1&route_id=r%20%2F%26", Json::Value(), false)) return false;
    if (sdk.get_multiple_routes() != 0 || !matches("GET", route +
        "?api_key=key%26value&limit=10&offset=0", Json::Value(), false)) return false;
    if (sdk.get_address("r", "5000000000") != 0 || !matches("GET", address +
        "?api_key=key%26value&route_destination_id=5000000000&route_id=r", Json::Value(), false)) return false;
    response = "{\"deleted\":true}";
    if (sdk.delete_route("r1,r2") != 0 || !matches("DELETE", route +
        "?api_key=key%26value&route_id=r1%2Cr2", Json::Value(), false)) return false;
    Json::Value data(Json::objectValue);
    data["addresses"][0]["route_destination_id"] = Json::Int64(5000000000LL);
    data["addresses"][0]["sequence_no"] = 2;
    data["addresses"][1]["route_destination_id"] = 2;
    data["addresses"][1]["sequence_no"] = 1;
    const auto original = data;
    if (sdk.update_route("r", data) != 0 || data != original ||
        !matches("PUT", route + "?api_key=key%26value&route_id=r", data, false)) return false;
    data = Json::Value(Json::objectValue);
    data["disable_optimization"] = "0";
    data["optimize"] = "Time";
    if (sdk.update_route("r", data) != 0 ||
        !matches("PUT", route + "?api_key=key%26value&route_id=r", data, false)) return false;
    return sdk.update_route("r", "d", data) == 0 && matches("PUT", route +
        "?api_key=key%26value&route_destination_id=d&route_id=r", data, false);
}

bool validation(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    const auto before = transfers;
    for (const char* invalid : {static_cast<const char*>(nullptr), ""}) {
        if (sdk.update_route(invalid, object, object) != CRoute4Me::ERR_PARAM ||
            sdk.update_address(invalid, "d", object) != CRoute4Me::ERR_PARAM ||
            sdk.update_address("r", invalid, object) != CRoute4Me::ERR_PARAM ||
            sdk.resequence_route(invalid, "Time") != CRoute4Me::ERR_PARAM ||
            sdk.resequence_route("r", invalid) != CRoute4Me::ERR_PARAM) return false;
    }
    for (const auto& invalid : {Json::Value(), Json::Value("text"), Json::Value(true), Json::Value(Json::arrayValue)}) {
        if (sdk.update_route("r", invalid, object) != CRoute4Me::ERR_PARAM_TP ||
            sdk.update_address("r", "d", invalid) != CRoute4Me::ERR_PARAM_TP ||
            sdk.update_route("r", object, invalid) != CRoute4Me::ERR_SYNTAX) return false;
    }
    for (const auto& invalid : {Json::Value(), object, Json::Value(Json::arrayValue)}) {
        Json::Value options(object);
        options["bad"] = invalid;
        if (sdk.update_route("r", object, options) != CRoute4Me::ERR_PARAM_TP) return false;
    }
    if (sdk.update_route("escape-failure", object, object) != CRoute4Me::ERR_CURL ||
        sdk.update_address("r", "escape-failure", object) != CRoute4Me::ERR_CURL ||
        sdk.resequence_route("r", "escape-failure") != CRoute4Me::ERR_CURL) return false;
    return transfers == before && detached();
}

bool errorsAndRecovery(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue);
    struct Failure { long http; const char* body; int error; };
    for (int operation = 0; operation < 3; ++operation) {
        auto call = [&] {
            if (operation == 0) return sdk.update_route("r", object, object);
            if (operation == 1) return sdk.update_address("r", "d", object);
            return sdk.resequence_route("r", "Time");
        };
        for (const auto& failure : {Failure{403, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, "{\"status\":true}", CRoute4Me::ERR_HTTP},
                Failure{200, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "not JSON", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"status\":false,\"status\":true}", CRoute4Me::ERR_JSON},
                Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200;
            response = "{\"stale\":true}";
            if (call() != 0) return false;
            status = failure.http;
            response = failure.body;
            const auto before = transfers;
            if (call() != failure.error || transfers != before + 1 || sdk.get_json_resp().isMember("stale") ||
                sdk.get_raw_resp() != response || !detached()) return false;
        }
        status = 200;
        response = "{\"status\":true}";
        transferResult = CURLE_RECV_ERROR;
        const bool failedTransfer = call() == CRoute4Me::ERR_CURL_RESP && detached();
        transferResult = CURLE_OK;
        failInfo = true;
        const bool failedInfo = call() == CRoute4Me::ERR_CURL_RESP && detached();
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        const bool failedSetup = call() == CRoute4Me::ERR_CURL_RESP && transfers == before && detached();
        failSetopt = false;
        if (!failedTransfer || !failedInfo || !failedSetup || call() != 0 || !detached()) return false;
    }
    return existingOperations(sdk);
}

#define CHECK_REMOVAL(condition) do { if (!(condition)) { \
    std::cerr << "Route destination removal line " << __LINE__ << ": " #condition "\n"; \
    return false; } } while (false)

bool removeDestination()
{
    CRoute4Me sdk("key&value", true);
    const std::string endpoint = "https://api.route4me.com/api.v4/address.php";
    const std::string url = endpoint + "?api_key=key%26value&route_destination_id=d&route_id=r";
    const std::string success = R"({"deleted":true,"route_destination_id":184536231,"next":"alias /&+?\u00e9"})";
    auto cleared = [](CRoute4Me& client) {
        return client.get_raw_resp().empty() && client.get_json_resp().isNull() && detached();
    };
    auto call = [&] { return sdk.remove_route_destination("r", "d"); };
    auto recover = [&] {
        status = 200;
        response = success;
        const auto before = transfers;
        return call() == 0 && transfers == before + 1 && matches("DELETE", url) &&
            !usedVerbose && sdk.get_raw_resp() == success;
    };

    CHECK_REMOVAL(recover());
    // Both arguments may refer to a string in the previous parsed response.
    const char* alias = sdk.get_json_resp()["next"].asCString();
    auto before = transfers;
    CHECK_REMOVAL(sdk.remove_route_destination(alias, alias) == 0 && transfers == before + 1 &&
        matches("DELETE", endpoint +
        "?api_key=key%26value&route_destination_id=alias%20%2F%26%2B%3F%C3%A9&route_id=alias%20%2F%26%2B%3F%C3%A9"));

    for (const char* invalid : {static_cast<const char*>(nullptr), ""}) {
        CHECK_REMOVAL(recover());
        before = transfers;
        CHECK_REMOVAL(sdk.remove_route_destination(invalid, "d") == CRoute4Me::ERR_PARAM &&
            transfers == before && cleared(sdk));
        CHECK_REMOVAL(recover());
        before = transfers;
        CHECK_REMOVAL(sdk.remove_route_destination("r", invalid) == CRoute4Me::ERR_PARAM &&
            transfers == before && cleared(sdk));
    }
    CRoute4Me noKey("");
    before = transfers;
    CHECK_REMOVAL(noKey.remove_route_destination("r", "d") == CRoute4Me::ERR_PARAM &&
        transfers == before && cleared(noKey));

    struct Failure { long http; const char* body; int error; };
    for (const auto& failure : {
            Failure{403, "{\"deleted\":true}", CRoute4Me::ERR_HTTP},
            Failure{200, "not JSON", CRoute4Me::ERR_JSON},
            Failure{200, "{\"deleted\":false}", CRoute4Me::ERR_API},
            Failure{200, "{}", CRoute4Me::ERR_JSON},
            Failure{200, "{\"deleted\":1}", CRoute4Me::ERR_JSON}}) {
        CHECK_REMOVAL(recover());
        status = failure.http;
        response = failure.body;
        before = transfers;
        CHECK_REMOVAL(call() == failure.error && transfers == before + 1 && matches("DELETE", url) &&
            !usedVerbose && sdk.get_raw_resp() == response);
        CHECK_REMOVAL(!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("next"));
    }

    CHECK_REMOVAL(recover());
    transferResult = CURLE_RECV_ERROR;
    before = transfers;
    const bool failedTransfer = call() == CRoute4Me::ERR_CURL_RESP && transfers == before + 1 && cleared(sdk);
    transferResult = CURLE_OK;
    CHECK_REMOVAL(failedTransfer && recover());

    response = R"({"deleted":true})";
    CHECK_REMOVAL(sdk.remove_address_from_route("r", "d") == 0 && matches("DELETE", address +
        "?api_key=key%26value&route_destination_id=d&route_id=r", Json::Value(), false) && usedVerbose);
    CHECK_REMOVAL(recover());
    return true;
}
#undef CHECK_REMOVAL
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk);
        if (!passed) std::cerr << "Route operation requests failed\n";
        if (passed) { passed = validation(sdk); if (!passed) std::cerr << "Route operation validation failed\n"; }
        if (passed) { passed = errorsAndRecovery(sdk); if (!passed) std::cerr << "Route operation errors/recovery failed\n"; }
        if (passed) { passed = removeDestination(); if (!passed) std::cerr << "Route destination removal failed\n"; }
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
