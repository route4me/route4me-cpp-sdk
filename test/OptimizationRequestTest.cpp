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

static bool check_optimization_reads(CRoute4Me& sdk)
{
    const std::string endpoint = "https://www.route4me.com/api.v4/optimization_problem.php";
    capturedRequest = {};
    sdk.get_optimization("opt/1");
    if (capturedRequest.method != "GET" || !capturedRequest.payload.empty() ||
        capturedRequest.url != endpoint + "?api_key=test&optimization_problem_id=opt%2F1")
        return false;

    capturedRequest = {};
    sdk.get_optimizations("1,2", 10, 5);
    return capturedRequest.method == "GET" && capturedRequest.payload.empty() &&
        capturedRequest.url == endpoint + "?api_key=test&limit=10&offset=5&state=1%2C2";
}

static bool check_destination_removal(CRoute4Me& sdk)
{
    capturedRequest = {};
    if (sdk.remove_address_from_optimization(nullptr, "optimization") != CRoute4Me::ERR_PARAM ||
        sdk.remove_address_from_optimization("42", nullptr) != CRoute4Me::ERR_PARAM ||
        sdk.remove_address_from_optimization("", "optimization") != CRoute4Me::ERR_PARAM ||
        sdk.remove_address_from_optimization("42", "") != CRoute4Me::ERR_PARAM ||
        !capturedRequest.url.empty())
        return false;

    sdk.remove_address_from_optimization("42", "opt/1");
    if (capturedRequest.method != "DELETE" || !capturedRequest.payload.empty() ||
        capturedRequest.url != "https://www.route4me.com/api.v4/address.php?api_key=test&optimization_problem_id=opt%2F1&route_destination_id=42")
        return false;

    Json::Value body(Json::objectValue);
    body["optimization_problem_ids"].append("opt/1");
    sdk.remove_optimization(body);
    Json::Value actual;
    return capturedRequest.method == "DELETE" &&
        capturedRequest.url == "https://www.route4me.com/api.v4/optimization_problem.php?api_key=test" &&
        Json::Reader().parse(capturedRequest.payload, actual) && actual == body;
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("test");
        passed = check_optimization(sdk) && check_optimization_reads(sdk) && check_destination_removal(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Incorrect optimization request or caller input handling\n";
    return passed ? 0 : 1;
}
