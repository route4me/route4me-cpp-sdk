#include "CurlRequestCapture.h"

#include <iostream>
#include <set>
#include <sstream>
#include <route4me.h>

static bool matchesGet(const std::string& endpoint, const std::set<std::string>& expected)
{
    const std::string prefix = endpoint + "?";
    if (capturedRequest.method != "GET" || !capturedRequest.payload.empty() ||
        !capturedRequest.url.starts_with(prefix)) {
        return false;
    }
    std::istringstream query(capturedRequest.url.substr(prefix.size()));
    std::set<std::string> fields;
    std::string field;
    while (std::getline(query, field, '&')) {
        if (!fields.insert(field).second)
            return false;
    }
    return fields == expected;
}

int main()
{
    CRoute4Me::init();
    bool addressMatches, routesMatch;
    {
        CRoute4Me sdk("test");
        sdk.get_address("route-123", "456");
        addressMatches = matchesGet(CRoute4Me::R4_ADDRESS_HOST,
            {"api_key=test", "route_id=route-123", "route_destination_id=456"});

        capturedRequest = {};
        sdk.get_multiple_routes();
        routesMatch = matchesGet(CRoute4Me::R4_ROUTE_HOST,
            {"api_key=test", "limit=10", "offset=0"});
    }
    CRoute4Me::cleanup();
    if (!addressMatches)
        std::cerr << "Single destination request has an incorrect endpoint or query\n";
    if (!routesMatch)
        std::cerr << "Route list request has an incorrect endpoint or query\n";
    return addressMatches && routesMatch ? 0 : 1;
}
