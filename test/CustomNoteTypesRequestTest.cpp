#include "SimulatedCurl.h"
#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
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
        passed = check(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Custom note types request check failed\n";
    return passed ? 0 : 1;
}
