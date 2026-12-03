#include "CurlRequestCapture.h"

#include <iostream>
#include <set>
#include <sstream>
#include <route4me.h>

class NoteClient : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;

    bool validateCoordinates(const Json::Value& latitude, const Json::Value& longitude)
    {
        Json::Value props(Json::objectValue);
        props["dev_lat"] = latitude;
        props["dev_lng"] = longitude;
        return validate(props, add_address_notes_req, 5);
    }
};

static bool checkCoordinates(NoteClient& sdk)
{
    const Json::Value valid[] = {-34.6037, -58.3816, 40.7128, -74, 0, Json::UInt(1)};
    for (const auto& coordinate : valid) {
        if (!sdk.validateCoordinates(coordinate, coordinate)) {
            std::cerr << "Numeric note coordinates were rejected\n";
            return false;
        }
    }

    const Json::Value invalid[] = {"-34.6037", Json::Value(Json::arrayValue),
                                  Json::Value(Json::objectValue)};
    for (const auto& coordinate : invalid) {
        if (sdk.validateCoordinates(coordinate, 0) ||
            sdk.get_err_code() != CRoute4Me::ERR_PARAM_TP ||
            sdk.validateCoordinates(0, coordinate) ||
            sdk.get_err_code() != CRoute4Me::ERR_PARAM_TP) {
            std::cerr << "An invalid note coordinate was accepted\n";
            return false;
        }
    }
    return true;
}

static bool checkRequest(CRoute4Me& sdk, const char* input, const Json::Value& expected)
{
    capturedRequest = {};
    sdk.add_route_notes("route-123", "456", input);
    const std::string prefix = std::string(CRoute4Me::R4_ADD_ROUTE_NOTES) + "?";
    Json::Value actual;
    if (capturedRequest.method != "POST" || !capturedRequest.url.starts_with(prefix) ||
        !Json::Reader().parse(capturedRequest.payload, actual) || actual != expected) {
        std::cerr << "Note request has an incorrect endpoint, method or body\n";
        return false;
    }

    std::set<std::string> fields;
    std::istringstream query(capturedRequest.url.substr(prefix.size()));
    std::string field;
    while (std::getline(query, field, '&')) {
        if (!fields.insert(field).second)
            return false;
    }
    return fields == std::set<std::string>{"api_key=test", "route_id=route-123",
        "address_id=456", "dev_lat=0", "dev_lng=1", "device_type=iphone"};
}

static bool checkNotes(NoteClient& sdk)
{
    Json::Value object(Json::objectValue);
    object["strUpdateType"] = "test";
    object["strNoteContents"] = "Quoted \"note\"\nNext line";
    object["details"]["value"] = 42;
    object["items"][0] = "first";
    const std::string input = Json::FastWriter().write(object);
    if (!checkRequest(sdk, input.c_str(), object) ||
        !checkRequest(sdk, "{}", Json::Value(Json::objectValue)))
        return false;

    const char* textNotes[] = {"info", "", "Note with \"quotes\"\nand a newline",
        "{invalid", "{\"x\":1} trailing note", "{\"x\":1} {}",
        "{\"x\":1} // trailing note", "{\"x\":1,}", "123", "null", "[]", "\"note\""};
    for (const char* text : textNotes) {
        if (!checkRequest(sdk, text, Json::Value(text)))
            return false;
    }

    capturedRequest = {};
    if (sdk.add_route_notes("route-123", "456", nullptr) != CRoute4Me::ERR_PARAM ||
        sdk.get_err_code() != CRoute4Me::ERR_PARAM || sdk.get_err_msg().empty() ||
        !capturedRequest.url.empty() || !capturedRequest.payload.empty()) {
        std::cerr << "A missing note was not rejected before sending a request\n";
        return false;
    }
    return checkRequest(sdk, "info", Json::Value("info"));
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        NoteClient sdk("test");
        passed = checkCoordinates(sdk) && checkNotes(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
