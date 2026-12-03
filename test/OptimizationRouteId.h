#pragma once

#include <route4me.h>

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
    const auto& response = sdk.get_json_resp();
    if (!response.isObject())
        return CRoute4Me::ERR_JSON;
    const auto& routes = response["routes"];
    if (routes.isNull())
        return 0;
    if (!routes.isArray())
        return CRoute4Me::ERR_JSON;
    if (routes.empty())
        return 0;
    if (!routes[0].isObject())
        return CRoute4Me::ERR_JSON;
    const auto& first_id = routes[0]["route_id"];
    if (first_id.isNull())
        return 0;
    if (!first_id.isString())
        return CRoute4Me::ERR_JSON;
    route_id = first_id.asString();
    return 0;
}
} // namespace optimization_example
