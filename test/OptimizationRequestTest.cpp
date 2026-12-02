#include "CurlRequestCapture.h"

#include <iostream>
#include <route4me.h>

static bool check_optimization(CRoute4Me &sdk)
{
    Json::Value stops(Json::arrayValue);
    stops[0]["address"] = "Test depot";
    stops[0]["lat"] = 40.0;
    stops[0]["lng"] = -74.0;
    CAddressArray addresses(stops);

    Json::Value bodyParameters(Json::objectValue);
    bodyParameters["route_name"] = "Test route";
    Json::Value parameters = bodyParameters;
    parameters["directions"] = true;
    parameters["optimized_callback_url"] = "https://example.invalid/done";
    const Json::Value original = parameters;

    for (int attempt = 0; attempt < 2; ++attempt) {
        capturedRequest = {};
        sdk.run_optimization(addresses, parameters);
        Json::Value body;
        if (parameters != original || capturedRequest.method != "POST" ||
            capturedRequest.url.find("directions=1") == std::string::npos ||
            capturedRequest.url.find("optimized_callback_url=https%3A%2F%2Fexample.invalid%2Fdone") == std::string::npos ||
            !Json::Reader().parse(capturedRequest.payload, body) ||
            body["addresses"] != stops || body["parameters"] != bodyParameters) {
            return false;
        }
    }
    return true;
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("test");
        passed = check_optimization(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Optimization changed the caller's input or sent incorrect parameters\n";
    return passed ? 0 : 1;
}
