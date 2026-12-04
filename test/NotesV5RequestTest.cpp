#include "SimulatedCurl.h"
#include <iostream>
#include <limits>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;
#define CHECK(x) do { if (!(x)) { std::cerr << "Note check failed at line " << __LINE__ << ": " << #x << '\n'; return false; } } while (false)
const std::string base = "https://wh.route4me.com/modules/api/v5.0/notes";
const char* methods[] = {"POST", "POST", "GET", "POST", "DELETE", "GET", "GET", "GET", "POST"};

Json::Value note()
{
    Json::Value data(Json::objectValue);
    data["route_id"] = "route-A";
    data["strNoteContents"] = std::string("caf\xc3\xa9 & / \0note", 15);
    data["address_id"] = Json::Int64(5000000000LL);
    data["destination_uuid"] = "00000000000000000000000000000001";
    data["file"] = "not-opened-local-file";
    data["custom_note_type"].append(1);
    data["custom_note_type"].append(1);
    data["extension"]["wide"] = std::numeric_limits<Json::UInt64>::max();
    data["extension"]["null"] = Json::Value();
    data["api_key"] = "body-only";
    return data;
}

Json::Value bodyFor(int operation)
{
    auto data = note();
    if (operation == 1) {
        data = Json::Value(Json::objectValue);
        data["notes"].append(note()); data["notes"].append(note());
        data["device_type"] = "web";
        data["extension"] = Json::Value();
    } else if (operation == 8) {
        data = Json::Value(Json::objectValue);
        data["note_custom_type"] = "Delivery & handling";
        data["note_custom_type_values"].append("one");
        data["note_custom_type_values"].append("one");
        data["note_custom_field_type"] = 2;
        data["extension"]["nullable"] = Json::Value();
    }
    return data;
}

int call(CRoute4Me& sdk, int op, const Json::Value& body, const char* id = "id",
         const Json::Value& query = Json::Value(Json::objectValue))
{
    switch (op) {
    case 0: return sdk.create_note_v5(body);
    case 1: return sdk.bulk_create_notes_v5(body);
    case 2: return sdk.get_note_v5(id);
    case 3: return sdk.update_note_v5(id, body);
    case 4: return sdk.delete_note_v5(id);
    case 5: return sdk.get_notes_by_route_v5(id, query);
    case 6: return sdk.get_notes_by_destination_v5(id, query);
    case 7: return sdk.get_notes_custom_types_v5();
    default: return sdk.create_notes_custom_type_v5(body);
    }
}

std::string pathFor(int op, const std::string& id)
{
    if (op == 1) return "/bulk-create";
    if (op >= 2 && op <= 4) return "/" + id;
    if (op == 5) return "/route/" + id;
    if (op == 6) return "/destination/" + id;
    if (op >= 7) return "/custom-types";
    return "";
}

bool matches(int op, const Json::Value& body, const std::string& id = "id", const std::string& query = "")
{
    CHECK(captured.method == methods[op]);
    CHECK(captured.url == base + pathFor(op, id) + "?api_key=key%26value" + query);
    CHECK(captured.headers == (std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"}));
    CHECK(!usedMime && !usedHeaderCallback && detached());
    if (op != 0 && op != 1 && op != 3 && op != 8) CHECK(captured.payload.empty());
    else {
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        Json::Value actual;
        std::string errors;
        std::istringstream input(captured.payload);
        CHECK(Json::parseFromStream(reader, input, &actual, &errors) && actual == body);
    }
    return true;
}

const char* success = R"({"note_id":5000000000,"note_uuid":"uuid","status":true,"async":true,"data":[],"total":5000000001,"current_page":1,"links":{"next":"https://example.invalid/next"},"extension":null})";

bool requests(CRoute4Me& sdk)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = Json::Value(Json::arrayValue);
    query["page"] = std::numeric_limits<Json::UInt64>::max();
    query["per_page"] = Json::Int64(5000000000LL);
    query["q &"] = "caf\xc3\xa9/+";
    query["scientific"] = 1.0e20;
    const auto originalQuery = query;
    for (int op = 0; op < 9; ++op) {
        auto body = bodyFor(op);
        const auto original = body;
        response = success;
        const auto before = transfers;
        CHECK(call(sdk, op, body, "id /+?&% caf\xc3\xa9", query) == 0 && transfers == before + 1);
        CHECK(body == original && query == originalQuery);
        CHECK(matches(op, original, "id%20%2F%2B%3F%26%25%20caf%C3%A9", op == 5 || op == 6 ?
            "&page=18446744073709551615&per_page=5000000000&q%20%26=caf%C3%A9%2F%2B&scientific=1e%2B20" : ""));
        CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp()["note_id"].asUInt64() == 5000000000ULL);
        CHECK(sdk.get_json_resp()["links"]["next"] == "https://example.invalid/next" && sdk.get_json_resp().isMember("extension"));
        if (op >= 2 && op <= 6) {
            CHECK(call(sdk, op, body, ".") == 0 && matches(op, body, "%2E"));
            CHECK(call(sdk, op, body, "..") == 0 && matches(op, body, "%2E%2E"));
            CHECK(call(sdk, op, body, "18446744073709551615") == 0 && matches(op, body, "18446744073709551615"));
        }
    }
    response = R"({"status":true,"async":false})";
    CHECK(sdk.bulk_create_notes_v5(bodyFor(1)) == 0 && sdk.get_json_resp()["async"] == false);
    response = R"({"status":true})";
    CHECK(sdk.bulk_create_notes_v5(bodyFor(1)) == 0 && !sdk.get_json_resp().isMember("async"));
    return true;
}

bool validation(CRoute4Me& sdk)
{
    const auto before = transfers;
    for (int op : {0, 1, 3, 8}) {
        for (const auto& bad : {Json::Value(), Json::Value(1), Json::Value(true), Json::Value("text"), Json::Value(Json::arrayValue)})
            CHECK(call(sdk, op, bad) == CRoute4Me::ERR_PARAM_TP);
    }
    for (int op = 2; op <= 6; ++op) {
        CHECK(call(sdk, op, bodyFor(op), nullptr) == CRoute4Me::ERR_PARAM);
        CHECK(call(sdk, op, bodyFor(op), "") == CRoute4Me::ERR_PARAM);
        CHECK(call(sdk, op, bodyFor(op), "escape-failure") == CRoute4Me::ERR_CURL);
    }
    for (const char* field : {"route_id", "strNoteContents"}) {
        auto bad = note(); bad.removeMember(field);
        CHECK(sdk.create_note_v5(bad) == CRoute4Me::ERR_PARAM_TP);
        auto batch = bodyFor(1); batch["notes"].append(bad);
        CHECK(sdk.bulk_create_notes_v5(batch) == CRoute4Me::ERR_PARAM_TP);
        bad[field] = "";
        CHECK(sdk.create_note_v5(bad) == CRoute4Me::ERR_PARAM_TP);
    }
    auto bad = bodyFor(1); bad["notes"] = Json::Value(Json::arrayValue);
    CHECK(sdk.bulk_create_notes_v5(bad) == CRoute4Me::ERR_PARAM_TP);
    bad["notes"].append(1);
    CHECK(sdk.bulk_create_notes_v5(bad) == CRoute4Me::ERR_PARAM_TP);
    bad = bodyFor(8); bad["note_custom_type_values"] = Json::Value(Json::arrayValue);
    CHECK(sdk.create_notes_custom_type_v5(bad) == CRoute4Me::ERR_PARAM_TP);
    bad["note_custom_type_values"].append(1);
    CHECK(sdk.create_notes_custom_type_v5(bad) == CRoute4Me::ERR_PARAM_TP);
    bad = bodyFor(8); bad["note_custom_type"] = "";
    CHECK(sdk.create_notes_custom_type_v5(bad) == CRoute4Me::ERR_PARAM_TP);
    for (int op : {5, 6}) {
        CHECK(call(sdk, op, Json::Value(), "id", Json::Value()) == CRoute4Me::ERR_PARAM_TP);
        for (const auto& value : {Json::Value(), Json::Value(Json::arrayValue), Json::Value(Json::objectValue)}) {
            Json::Value query(Json::objectValue); query["option"] = value;
            CHECK(call(sdk, op, Json::Value(), "id", query) == CRoute4Me::ERR_PARAM_TP);
        }
        for (const char* field : {"page", "per_page"}) {
            for (const auto& value : {Json::Value(0), Json::Value(-1), Json::Value(1.0), Json::Value(true), Json::Value("1")}) {
                Json::Value query(Json::objectValue); query[field] = value;
                CHECK(call(sdk, op, Json::Value(), "id", query) == CRoute4Me::ERR_PARAM_TP);
            }
        }
        Json::Value query(Json::objectValue); query["option"] = "escape-failure";
        CHECK(call(sdk, op, Json::Value(), "id", query) == CRoute4Me::ERR_CURL);
    }
    CRoute4Me noKey(""), badKey("escape-failure");
    for (int op = 0; op < 9; ++op) {
        CHECK(call(noKey, op, bodyFor(op)) == CRoute4Me::ERR_PARAM);
        CHECK(call(badKey, op, bodyFor(op)) == CRoute4Me::ERR_CURL);
    }
    CHECK(transfers == before && detached() && sdk.get_json_resp().isNull() && sdk.get_raw_resp().empty());
    return true;
}

bool errorsAndReuse(CRoute4Me& sdk)
{
    for (int op = 0; op < 9; ++op) {
        const auto body = bodyFor(op);
        struct Failure { long http; const char* body; int error; };
        for (const auto& failure : {Failure{303, "{}", CRoute4Me::ERR_HTTP}, Failure{403, "{}", CRoute4Me::ERR_HTTP},
                Failure{503, success, CRoute4Me::ERR_HTTP}, Failure{200, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{202, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{204, "", CRoute4Me::ERR_CURL_EMPTY},
                Failure{200, "{", CRoute4Me::ERR_JSON}, Failure{200, "{} trailing", CRoute4Me::ERR_JSON},
                Failure{200, "{\"status\":true,\"status\":false}", CRoute4Me::ERR_JSON}, Failure{200, "1", CRoute4Me::ERR_JSON},
                Failure{200, "[]", CRoute4Me::ERR_JSON}, Failure{200, "{\"errors\":[\"denied\"]}", CRoute4Me::ERR_API}}) {
            status = 200; response = success;
            CHECK(call(sdk, op, body) == 0);
            status = failure.http; response = failure.body;
            const auto before = transfers;
            CHECK(call(sdk, op, body) == failure.error && transfers == before + 1 && detached());
            CHECK(sdk.get_raw_resp() == response && (!sdk.get_json_resp().isObject() || !sdk.get_json_resp().isMember("note_uuid")));
        }
        status = 200;
        if (op == 1 || op == 4 || op >= 7) {
            for (const char* malformed : {"{}", "{\"status\":1}", "{\"status\":null}", "{\"status\":\"true\"}"}) {
                response = malformed;
                CHECK(call(sdk, op, body) == CRoute4Me::ERR_JSON && sdk.get_raw_resp() == response);
            }
            response = R"({"status":false,"detail":"retained"})";
            CHECK(call(sdk, op, body) == CRoute4Me::ERR_API && sdk.get_json_resp()["detail"] == "retained");
        }
        if (op >= 5) {
            response = R"({"status":true,"data":{}})";
            CHECK(call(sdk, op, body) == CRoute4Me::ERR_JSON);
        }
        if (op == 1) {
            response = R"({"status":true,"async":1})";
            CHECK(call(sdk, op, body) == CRoute4Me::ERR_JSON);
        }
        response = success;
        transferResult = CURLE_RECV_ERROR;
        CHECK(call(sdk, op, body) == CRoute4Me::ERR_CURL_RESP && detached());
        transferResult = CURLE_OK;
        failInfo = true;
        CHECK(call(sdk, op, body) == CRoute4Me::ERR_CURL_RESP && detached());
        failInfo = false;
        failSetopt = true;
        const auto before = transfers;
        CHECK(call(sdk, op, body) == CRoute4Me::ERR_CURL_RESP && transfers == before && detached());
        failSetopt = false;
        CHECK(call(sdk, op, body) == 0 && matches(op, body));
    }
    Json::Value ids(Json::arrayValue); ids.append("one");
    status = 202; response.clear();
    responseHeaders = "HTTP/1.1 202 Accepted\r\nX-Job-Id: prior\r\nLocation: prior\r\n\r\n";
    CHECK(sdk.bulk_activate_vehicles(ids) == 0 && usedHeaderCallback);
    status = 200; response = success;
    CHECK(sdk.get_note_v5("id") == 0 && matches(2, Json::Value()) && !sdk.get_json_resp().isMember("jobId"));
    // Keep /custom-note-type separate from /notes/custom-types, including shape.
    response = "[]";
    CHECK(sdk.get_custom_note_types_v5() == 0 && sdk.get_json_resp().isArray());
    CHECK(captured.url == "https://wh.route4me.com/modules/api/v5.0/custom-note-type?api_key=key%26value");
    response = success;
    CHECK(sdk.get_notes_custom_types_v5() == 0 && matches(7, Json::Value()));
    status = 503; response = "{\"legacy\":true}";
    CHECK(sdk.get_route_notes("route", "destination") == 0 && captured.headers.empty() && captured.payload.empty() && detached());
    responseHeaders.clear(); status = 200; response = success;
    return sdk.create_note_v5(note()) == 0 && matches(0, note());
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = requests(sdk) && validation(sdk) && errorsAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
