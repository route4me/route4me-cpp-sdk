#include "CurlRequestCapture.h"

#include <cstring>
#include <iostream>
#include <string_view>
#include <curl/curl.h>
#include <route4me.h>

namespace {
const char* key = "constructor /?&+#%";
const std::string encodedKey = "constructor%20%2F%3F%26%2B%23%25";
const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/address-book/groups";
bool rejectEscape = false;

bool checkGroups(CRoute4Me& sdk)
{
    capturedRequest = {};
    sdk.get_address_book_groups();
    const std::vector<std::string> headers = {"Content-Type: application/json", "Accept: application/json"};
    return capturedRequest.method == "GET" && capturedRequest.url == endpoint + "?api_key=" + encodedKey &&
           capturedRequest.payload.empty() && capturedRequest.headers == headers;
}

bool checkReuse(CRoute4Me& sdk)
{
    Json::Value contact(Json::objectValue);
    contact["address_1"] = "Offline example";
    sdk.add_address_book_contacts(contact);
    if (capturedRequest.method != "POST" || capturedRequest.payload.empty() || !checkGroups(sdk))
        return false;

    capturedRequest = {};
    sdk.get_address_book_contacts("123");
    return capturedRequest.method == "GET" && capturedRequest.payload.empty() && capturedRequest.headers.empty() &&
           capturedRequest.url == std::string(CRoute4Me::R4_ADDRESS_BOOK) + "?address_id=123&api_key=" + encodedKey &&
           checkGroups(sdk);
}

bool checkEncodingFailure(CRoute4Me& sdk)
{
    capturedRequest = {};
    rejectEscape = true;
    const int result = sdk.get_address_book_groups();
    rejectEscape = false;
    return result == CRoute4Me::ERR_CURL && sdk.get_err_code() == CRoute4Me::ERR_CURL &&
           !sdk.get_err_msg().empty() && capturedRequest.url.empty() && checkGroups(sdk);
}
} // namespace

extern "C" char *__real_curl_easy_escape(CURL *, const char *, int);
extern "C" char *__wrap_curl_easy_escape(CURL *handle, const char *input, int length)
{
    const size_t size = length == 0 ? std::strlen(input) : static_cast<size_t>(length);
    if (rejectEscape && std::string_view(input, size) == key)
        return nullptr;
    return __real_curl_easy_escape(handle, input, length);
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk(key);
        passed = checkGroups(sdk);
        passed &= checkReuse(sdk);
        passed &= checkEncodingFailure(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Address book group request, reuse or encoding failure check failed\n";
    return passed ? 0 : 1;
}
