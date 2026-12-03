#include "CurlRequestCapture.h"

#include <cstdarg>
#include <curl/curl.h>

CapturedRequest capturedRequest;

namespace {
CapturedRequest pending;
std::string customMethod;
}

extern "C" void __real_curl_easy_reset(CURL *);
extern "C" void __wrap_curl_easy_reset(CURL *handle)
{
    pending = {};
    customMethod.clear();
    __real_curl_easy_reset(handle);
}

extern "C" CURLcode __wrap_curl_easy_setopt(CURL *, CURLoption option, ...)
{
    va_list args;
    va_start(args, option);
    if (option == CURLOPT_CUSTOMREQUEST) {
        const char *method = va_arg(args, const char *);
        customMethod = method ? method : "";
    } else if (option == CURLOPT_POST && va_arg(args, long)) {
        pending.method = "POST";
    } else if (option == CURLOPT_HTTPGET && va_arg(args, long)) {
        pending.method = "GET";
        pending.payload.clear();
    } else if (option == CURLOPT_POSTFIELDS) {
        const char *payload = va_arg(args, const char *);
        pending.payload = payload ? payload : "";
        pending.method = "POST";
    } else if (option == CURLOPT_MIMEPOST) {
        if (va_arg(args, curl_mime*))
            pending.method = "POST";
    } else if (option == CURLOPT_URL) {
        pending.url = va_arg(args, const char *);
    } else if (option == CURLOPT_HTTPHEADER) {
        pending.headers.clear();
        for (auto* header = va_arg(args, curl_slist*); header; header = header->next)
            pending.headers.emplace_back(header->data);
    }
    va_end(args);
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_perform(CURL *)
{
    capturedRequest = pending;
    if (!customMethod.empty())
        capturedRequest.method = customMethod;
    return CURLE_OK;
}
