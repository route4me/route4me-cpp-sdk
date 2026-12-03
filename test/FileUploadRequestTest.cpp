#include "CurlRequestCapture.h"
#include <curl/curl.h>
#include <route4me.h>
#include <iostream>

namespace {
bool namedFilePart = false;
curl_mimepart* namedPart = nullptr;
std::string fieldName, filePath;
}

extern "C" CURLcode __real_curl_mime_name(curl_mimepart*, const char*);
extern "C" CURLcode __wrap_curl_mime_name(curl_mimepart* part, const char* name)
{
    fieldName = name;
    namedPart = part;
    return __real_curl_mime_name(part, name);
}

extern "C" CURLcode __wrap_curl_mime_filedata(curl_mimepart* part, const char* path)
{
    namedFilePart = part && part == namedPart;
    namedPart = nullptr;
    filePath = path;
    return CURLE_OK;
}

static bool checkRequests(CRoute4Me& sdk)
{
    const char* path = "test directory/stops.csv";
    if (sdk.upload_file(nullptr) != CRoute4Me::ERR_PARAM || !capturedRequest.url.empty())
        return false;
    sdk.upload_file(path);
    if (!namedFilePart || fieldName != "strFilename" || filePath != path ||
        capturedRequest.method != "POST" || !capturedRequest.payload.empty() ||
        capturedRequest.url != std::string(CRoute4Me::UPLOAD_SERVICE) + "?api_key=test&format=json")
        return false;

    sdk.preview_file("job/42");
    if (capturedRequest.method != "GET" ||
        capturedRequest.url != std::string(CRoute4Me::PREVIEW_SERVICE) + "?api_key=test&format=json&strUploadID=job%2F42")
        return false;
    sdk.upload_geocoding("job/42");
    if (capturedRequest.method != "POST" || !capturedRequest.payload.empty() ||
        capturedRequest.url != std::string(CRoute4Me::UPLOAD_GEOCODING) + "?api_key=test&strUploadID=job%2F42")
        return false;

    capturedRequest = {};
    if (sdk.upload_geocoding_addresses(Json::Value(Json::objectValue)) != CRoute4Me::ERR_PARAM_TP ||
        !capturedRequest.url.empty())
        return false;
    Json::Value rows(Json::arrayValue);
    rows[0]["address"] = "Example Street";
    Json::Value expected(Json::objectValue), actual;
    expected["rows"] = rows;
    sdk.upload_geocoding_addresses(rows);
    return rows == expected["rows"] && capturedRequest.method == "POST" &&
           capturedRequest.url == "https://www.route4me.com/actions/upload/json-geocode.php?api_key=test" &&
           Json::Reader().parse(capturedRequest.payload, actual) && actual == expected;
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
        std::cerr << "Incorrect file upload or geocoding request\n";
    return passed ? 0 : 1;
}
