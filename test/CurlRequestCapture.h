#pragma once

#include <string>
#include <vector>

struct CapturedRequest {
    std::string method = "GET";
    std::string url;
    std::string payload;
    std::vector<std::string> headers;
};

extern CapturedRequest capturedRequest;
