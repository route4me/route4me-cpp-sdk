#pragma once

#include "CurlRequestCapture.h"
#include <curl/curl.h>

// Deterministic transport shared by standalone offline request tests.
// No request reaches libcurl's network transfer implementation.
namespace simulated_curl {
extern CapturedRequest captured;
extern std::string response;
extern long status;
extern CURLcode transferResult;
extern bool failInfo, failSetopt;
extern bool usedMime;
extern curl_mime* attachedMime;
extern unsigned transfers;
bool detached();
}
