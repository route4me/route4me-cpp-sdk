#include "CurlRequestCapture.h"

#include <iostream>
#include <sstream>
#include <route4me.h>

static bool detectedRequest(const char* field, bool flag)
{
    Json::Value expected(Json::objectValue);
    expected[field] = flag;
    std::istringstream payload(capturedRequest.payload);
    Json::Value actual;
    std::string errors;
    const std::vector<std::string> headers = {"Content-Type: application/json", "Accept: application/json"};
    return capturedRequest.method == "PUT" &&
        capturedRequest.url == "https://api.route4me.com/api.v4/address.php?api_key=test&route_destination_id=42&route_id=route%2F1" &&
        capturedRequest.headers == headers &&
        Json::parseFromStream(Json::CharReaderBuilder{}, payload, &actual, &errors) && actual == expected;
}

static bool memberRequest(const std::string& url)
{
    return capturedRequest.method == "PUT" && capturedRequest.url == url &&
        capturedRequest.payload.empty() && capturedRequest.headers.empty();
}

static bool checkRequests(CRoute4Me& client)
{
    if (client.mark_address_visited(nullptr, "42", true, 7) != CRoute4Me::ERR_PARAM ||
        client.mark_address_departed("route", "", false, 7) != CRoute4Me::ERR_PARAM ||
        client.mark_address_detected_visited("", "42", true) != CRoute4Me::ERR_PARAM ||
        client.mark_address_detected_departed("route", nullptr, false) != CRoute4Me::ERR_PARAM ||
        !capturedRequest.url.empty())
        return false;

    client.mark_address_detected_visited("route/1", "42", false);
    if (!detectedRequest("is_visited", false))
        return false;
    client.mark_address_visited("route/1", "42", true, 7);
    if (!memberRequest("https://api.route4me.com/api/address/update_address_visited.php?address_id=42&api_key=test&is_visited=1&member_id=7&route_id=route%2F1"))
        return false;
    client.mark_address_detected_departed("route/1", "42", true);
    if (!detectedRequest("is_departed", true))
        return false;
    client.mark_address_departed("route/1", "42", false, 7);
    return memberRequest("https://api.route4me.com/api/route/mark_address_departed.php?address_id=42&api_key=test&is_departed=0&member_id=7&route_id=route%2F1");
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me client("test");
        passed = checkRequests(client);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Incorrect member or detected destination status request.\n";
    return passed ? 0 : 1;
}
