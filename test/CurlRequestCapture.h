#pragma once

#include <string>

struct CapturedRequest {
    std::string method;
    std::string url;
    std::string payload;
};

extern CapturedRequest capturedRequest;
