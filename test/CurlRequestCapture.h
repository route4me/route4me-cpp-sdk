#pragma once

#include <string>

struct CapturedRequest {
    std::string method = "GET";
    std::string url;
    std::string payload;
};

extern CapturedRequest capturedRequest;
