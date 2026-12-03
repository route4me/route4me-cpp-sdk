#pragma once

#include <route4me.h>
#include <sstream>

namespace optimization_example {
// The API returns all routes. Match the documented GetRouteId helper by
// selecting only the first route, without polling or discarding the response.
inline int first_route_id(CRoute4Me& sdk, const char* optimization_id, std::string& route_id)
{
    route_id.clear();
    if (!optimization_id || !*optimization_id)
        return CRoute4Me::ERR_PARAM;
    Json::Value query(Json::objectValue);
    query["optimization_problem_id"] = optimization_id;
    query["wait_for_final_state"] = 1;
    const int result = sdk.get_route_q(query);
    if (result != 0)
        return result;
    // The legacy request retains its parsing behavior. This example rejects
    // ambiguous JSON and incomplete route records before reporting an ID.
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    Json::Value response;
    std::string errors;
    std::istringstream input(sdk.get_raw_resp());
    if (!Json::parseFromStream(reader, input, &response, &errors))
        return CRoute4Me::ERR_JSON;
    if (!response.isObject())
        return CRoute4Me::ERR_JSON;
    const auto& routes = response["routes"];
    if (!routes.isArray())
        return CRoute4Me::ERR_JSON;
    if (routes.empty())
        return 0;
    if (!routes[0].isObject())
        return CRoute4Me::ERR_JSON;
    const auto& first_id = routes[0]["route_id"];
    if (!first_id.isString() || first_id.asString().empty())
        return CRoute4Me::ERR_JSON;
    route_id = first_id.asString();
    return 0;
}
} // namespace optimization_example
