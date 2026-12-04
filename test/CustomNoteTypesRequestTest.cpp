#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
bool legacy(CRoute4Me& sdk)
{
    using namespace simulated_curl;
    const std::string endpoint = "https://api.route4me.com/api.v4/note_custom_types.php?api_key=key%26value";
    response = R"([{"note_custom_type_id":5000000000,"values":["first","second"]}])";
    if (sdk.get_custom_note_types_v4() != 0 || captured.url != endpoint ||
        captured.method != "GET" || !captured.payload.empty() || sdk.get_json_resp().size() != 1 || !detached())
        return false;
    Json::Value definition(Json::objectValue);
    definition["type"] = "Delivery";
    definition["values"].append("Signed");
    response = R"({"result":"OK","affected":1,"extra":false})";
    if (sdk.create_custom_note_type_v4(definition) != 0 || captured.method != "POST" || captured.url != endpoint ||
        sdk.get_json_resp()["affected"] != 1 || sdk.get_json_resp()["extra"] != false)
        return false;
    std::istringstream input(captured.payload);
    Json::Value body;
    std::string errors;
    if (!Json::parseFromStream(Json::CharReaderBuilder(), input, &body, &errors) || body != definition)
        return false;
    response = R"({"result":"OK","affected":0})";
    if (sdk.delete_custom_note_type_v4(5000000000LL) != 0 || captured.method != "DELETE" || captured.url != endpoint)
        return false;
    std::istringstream deleted(captured.payload);
    if (!Json::parseFromStream(Json::CharReaderBuilder(), deleted, &body, &errors) ||
        body.size() != 1 || body["id"].asInt64() != 5000000000LL)
        return false;
    const auto before = transfers;
    if (sdk.delete_custom_note_type_v4(0) != CRoute4Me::ERR_PARAM ||
        sdk.create_custom_note_type_v4(Json::Value()) != CRoute4Me::ERR_PARAM_TP || transfers != before)
        return false;
    response = R"({"result":"rejected"})";
    if (sdk.delete_custom_note_type_v4(1) != CRoute4Me::ERR_API || sdk.get_raw_resp() != response) return false;
    response = R"({"result":"OK"})";
    if (sdk.create_custom_note_type_v4(definition) != CRoute4Me::ERR_JSON) return false;
    status = 403;
    if (sdk.get_custom_note_types_v4() != CRoute4Me::ERR_HTTP || !detached()) return false;
    status = 200;
    response = "[]";
    return sdk.get_custom_note_types_v4() == 0 && sdk.get_json_resp().empty() && detached();
}

bool check(CRoute4Me& sdk)
{
    using namespace simulated_curl;
    const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/custom-note-type?api_key=key%26value";
    response = R"([{"note_custom_type_id":42,"note_custom_type_values":["one"],"extra":null}])";
    if (sdk.get_custom_note_types_v5() != 0 || captured.method != "GET" || captured.url != endpoint ||
        !captured.payload.empty() || sdk.get_json_resp()[0]["note_custom_type_id"] != 42 || !detached())
        return false;
    const auto before = transfers;
    if (sdk.create_custom_note_type_v5(Json::Value(Json::arrayValue)) != CRoute4Me::ERR_PARAM_TP || transfers != before)
        return false;
    Json::Value definition(Json::objectValue);
    definition["type"] = "Drop-off";
    definition["values"].append("left at desk");
    definition["values"].append("left at desk");
    definition["extra"] = Json::Value();
    const auto original = definition;
    for (const char* result : {R"({"type":"Drop-off","values":[]})", R"({"result":"OK","affected":1})"}) {
        response = result;
        if (sdk.create_custom_note_type_v5(definition) != 0 || captured.method != "POST" || captured.url != endpoint ||
            sdk.get_raw_resp() != response || !sdk.get_json_resp().isObject() || original != definition || !detached())
            return false;
        std::istringstream input(captured.payload);
        Json::Value actual;
        std::string errors;
        if (!Json::parseFromStream(Json::CharReaderBuilder(), input, &actual, &errors) || actual != original)
            return false;
    }
    response = "[]";
    if (sdk.create_custom_note_type_v5(definition) != CRoute4Me::ERR_JSON || !detached()) return false;
    response = "{}";
    if (sdk.get_custom_note_types_v5() != CRoute4Me::ERR_JSON || !detached()) return false;
    status = 403;
    if (sdk.create_custom_note_type_v5(definition) != CRoute4Me::ERR_HTTP || !detached()) return false;
    status = 200;
    response = "[]";
    return sdk.get_custom_note_types_v5() == 0 && sdk.get_json_resp().empty() && detached();
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("key&value");
        passed = check(sdk) && legacy(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Custom note types request check failed\n";
    return passed ? 0 : 1;
}
