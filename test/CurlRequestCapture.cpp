#include "CurlRequestCapture.h"

#include <cstdarg>
#include <curl/curl.h>

CapturedRequest capturedRequest;

extern "C" CURLcode __wrap_curl_easy_setopt(CURL *, CURLoption option, ...)
{
    va_list args;
    va_start(args, option);
    if (option == CURLOPT_CUSTOMREQUEST) {
        const char *method = va_arg(args, const char *);
        capturedRequest.method = method ? method : "";
    } else if (option == CURLOPT_POST && va_arg(args, long)) {
        capturedRequest.method = "POST";
    } else if (option == CURLOPT_POSTFIELDS) {
        capturedRequest.payload = va_arg(args, const char *);
    } else if (option == CURLOPT_URL) {
        capturedRequest.url = va_arg(args, const char *);
    }
    va_end(args);
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_perform(CURL *)
{
    return CURLE_OK;
}
