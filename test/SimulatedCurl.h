#pragma once

#include "CurlRequestCapture.h"
#include <curl/curl.h>

// Deterministic transport shared by standalone offline request tests.
// No request reaches libcurl's network transfer implementation.
namespace simulated_curl {
extern CapturedRequest captured;
// A multi-request fixture can select the next response from the captured request.
extern void (*onRequest)(const CapturedRequest&);
// Optional bounded producer. Runs after headers instead of sending response;
// it may deliver several chunks and then return a transfer error.
extern CURLcode (*streamResponse)(curl_write_callback receiver, void* receiver_data);
extern std::string response;
extern std::string responseHeaders;
extern std::string redirectUrl;
extern long status;
extern CURLcode transferResult;
extern bool failInfo, failSetopt;
extern bool usedMime;
extern curl_mime* attachedMime;
extern curl_httppost* attachedLegacyForm;
extern bool usedLegacyForm;
extern bool usedHeaderCallback;
extern bool usedVerbose;
extern unsigned transfers;
bool detached();
}
