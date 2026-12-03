#include "OfflineTransport.h"

#include <algorithm>
#include <cstdarg>
#include <curl/curl.h>

namespace {
std::string expectedUrl, responseBody, pendingUrl;
curl_write_callback receiver = nullptr;
void* receiverData = nullptr;
bool getRequest = false;
unsigned transfers = 0;
bool completed = false;
}

void expectRequest(const std::string& url, const std::string& response)
{
    expectedUrl = url;
    responseBody = response;
    transfers = 0;
    completed = false;
}

bool requestCompleted() { return completed && transfers == 1; }

extern "C" void __real_curl_easy_reset(CURL*);
extern "C" void __wrap_curl_easy_reset(CURL* handle)
{
    pendingUrl.clear();
    receiver = nullptr;
    receiverData = nullptr;
    getRequest = false;
    __real_curl_easy_reset(handle);
}

extern "C" CURLcode __wrap_curl_easy_setopt(CURL*, CURLoption option, ...)
{
    va_list args;
    va_start(args, option);
    if (option == CURLOPT_URL)
        pendingUrl = va_arg(args, const char*);
    else if (option == CURLOPT_WRITEFUNCTION)
        receiver = va_arg(args, curl_write_callback);
    else if (option == CURLOPT_WRITEDATA)
        receiverData = va_arg(args, void*);
    else if (option == CURLOPT_HTTPGET)
        getRequest = va_arg(args, long) == 1;
    va_end(args);
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_perform(CURL*)
{
    ++transfers;
    // Never enter libcurl's actual transfer path, even on a contract mismatch.
    if (!getRequest || pendingUrl != expectedUrl || !receiver || !receiverData)
        return CURLE_FAILED_INIT;
    for (size_t offset = 0; offset < responseBody.size(); offset += 8) {
        const size_t length = std::min(size_t(8), responseBody.size() - offset);
        if (receiver(responseBody.data() + offset, 1, length, receiverData) != length)
            return CURLE_WRITE_ERROR;
    }
    completed = true;
    return CURLE_OK;
}
