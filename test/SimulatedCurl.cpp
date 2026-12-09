#include "SimulatedCurl.h"

#include <cstdarg>
#include <string_view>

namespace simulated_curl {
CapturedRequest captured;
void (*onRequest)(const CapturedRequest&) = nullptr;
CURLcode (*streamResponse)(curl_write_callback, void*) = nullptr;
std::string response = "{\"status\":true,\"extension\":null}";
std::string responseHeaders;
std::string redirectUrl;
long status = 200;
CURLcode transferResult = CURLE_OK;
bool failInfo = false, failSetopt = false;
bool usedMime = false;
curl_mime* attachedMime = nullptr;
curl_httppost* attachedLegacyForm = nullptr;
bool usedLegacyForm = false;
bool usedHeaderCallback = false;
bool usedVerbose = false;
unsigned transfers = 0;
namespace {
CapturedRequest pending;
bool pendingVerbose = false;
std::string customMethod;
curl_write_callback receiver = nullptr;
void* receiverData = nullptr;
curl_write_callback headerReceiver = nullptr;
void* headerData = nullptr;
}
bool detached() { return !receiver && !receiverData && !attachedMime && !attachedLegacyForm && !headerReceiver && !headerData; }
}

extern "C" void __real_curl_easy_reset(CURL*);
extern "C" void __wrap_curl_easy_reset(CURL* handle)
{
    using namespace simulated_curl;
    pending = {};
    pendingVerbose = false;
    customMethod.clear();
    receiver = nullptr;
    receiverData = nullptr;
    attachedMime = nullptr;
    attachedLegacyForm = nullptr;
    headerReceiver = nullptr;
    headerData = nullptr;
    __real_curl_easy_reset(handle);
}

extern "C" CURLcode __wrap_curl_easy_setopt(CURL*, CURLoption option, ...)
{
    using namespace simulated_curl;
    if (failSetopt && option == CURLOPT_URL)
        return CURLE_OUT_OF_MEMORY;
    va_list args;
    va_start(args, option);
    bool legacyFormOption = false;
    CURL_IGNORE_DEPRECATION(legacyFormOption = option == CURLOPT_HTTPPOST;)
    if (option == CURLOPT_URL)
        pending.url = va_arg(args, const char*);
    else if (option == CURLOPT_VERBOSE)
        pendingVerbose = va_arg(args, long) != 0;
    else if (option == CURLOPT_CUSTOMREQUEST)
        customMethod = va_arg(args, const char*);
    else if (option == CURLOPT_HTTPGET && va_arg(args, long))
        pending.method = "GET";
    else if (option == CURLOPT_POST && va_arg(args, long))
        pending.method = "POST";
    else if (option == CURLOPT_POSTFIELDS) {
        pending.payload = va_arg(args, const char*);
        pending.method = "POST";
    } else if (option == CURLOPT_MIMEPOST) {
        attachedMime = va_arg(args, curl_mime*);
        if (attachedMime) pending.method = "POST";
    } else if (legacyFormOption) {
        attachedLegacyForm = va_arg(args, curl_httppost*);
        if (attachedLegacyForm) pending.method = "POST";
    } else if (option == CURLOPT_WRITEFUNCTION)
        receiver = va_arg(args, curl_write_callback);
    else if (option == CURLOPT_WRITEDATA)
        receiverData = va_arg(args, void*);
    else if (option == CURLOPT_HEADERFUNCTION)
        headerReceiver = va_arg(args, curl_write_callback);
    else if (option == CURLOPT_HEADERDATA)
        headerData = va_arg(args, void*);
    else if (option == CURLOPT_HTTPHEADER) {
        for (auto* header = va_arg(args, curl_slist*); header; header = header->next)
            pending.headers.emplace_back(header->data);
    }
    va_end(args);
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_perform(CURL*)
{
    using namespace simulated_curl;
    ++transfers;
    captured = pending;
    usedVerbose = pendingVerbose;
    usedMime = attachedMime != nullptr;
    usedLegacyForm = attachedLegacyForm != nullptr;
    usedHeaderCallback = headerReceiver != nullptr;
    if (!customMethod.empty())
        captured.method = customMethod;
    if (onRequest)
        onRequest(captured);
    if (transferResult != CURLE_OK)
        return transferResult;
    if (!receiver || !receiverData)
        return CURLE_FAILED_INIT;
    if (headerReceiver) {
        if (!headerData)
            return CURLE_FAILED_INIT;
        for (size_t offset = 0; offset < responseHeaders.size();) {
            const size_t end = responseHeaders.find('\n', offset);
            const size_t count = (end == std::string::npos ? responseHeaders.size() : end + 1) - offset;
            if (headerReceiver(responseHeaders.data() + offset, 1, count, headerData) != count)
                return CURLE_WRITE_ERROR;
            offset += count;
        }
    }
    if (streamResponse)
        return streamResponse(receiver, receiverData);
    if (!response.empty() && receiver(response.data(), 1, response.size(), receiverData) != response.size())
        return CURLE_WRITE_ERROR;
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_getinfo(CURL*, CURLINFO info, ...)
{
    using namespace simulated_curl;
    if (failInfo || (info != CURLINFO_RESPONSE_CODE && info != CURLINFO_REDIRECT_URL))
        return CURLE_BAD_FUNCTION_ARGUMENT;
    va_list args;
    va_start(args, info);
    if (info == CURLINFO_RESPONSE_CODE)
        *va_arg(args, long*) = status;
    else
        *va_arg(args, char**) = redirectUrl.empty() ? nullptr : redirectUrl.data();
    va_end(args);
    return CURLE_OK;
}

extern "C" char* __real_curl_easy_escape(CURL*, const char*, int);
extern "C" char* __wrap_curl_easy_escape(CURL* handle, const char* text, int length)
{
    if (std::string_view(text, length) == "escape-failure")
        return nullptr;
    return __real_curl_easy_escape(handle, text, length);
}
