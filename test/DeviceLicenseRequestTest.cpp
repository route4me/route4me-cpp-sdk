#include "CurlRequestCapture.h"

#include <iostream>
#include <sstream>
#include <route4me.h>

static bool checkVerification(CRoute4Me& client)
{
    capturedRequest = {};
    if (client.verify_device_license(nullptr, "ipad") != CRoute4Me::ERR_PARAM ||
        client.verify_device_license("device", nullptr) != CRoute4Me::ERR_PARAM ||
        client.verify_device_license("", "ipad") != CRoute4Me::ERR_PARAM ||
        client.verify_device_license("device", "") != CRoute4Me::ERR_PARAM ||
        !capturedRequest.url.empty())
        return false;

    client.verify_device_license("test & device", "ipad");
    Json::Value expected(Json::objectValue);
    expected["device_id"] = "test & device";
    expected["device_type"] = "ipad";
    expected["format"] = "json";
    Json::Value actual;
    std::string errors;
    std::istringstream payload(capturedRequest.payload);
    return capturedRequest.method == "POST" &&
        capturedRequest.url == "https://api.route4me.com/api/device/verify_device_license.php?api_key=test" &&
        capturedRequest.headers == std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} &&
        Json::parseFromStream(Json::CharReaderBuilder{}, payload, &actual, &errors) && actual == expected;
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me client("test");
        passed = checkVerification(client);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Incorrect device license verification request or input validation.\n";
    return passed ? 0 : 1;
}
