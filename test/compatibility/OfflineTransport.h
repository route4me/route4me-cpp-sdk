#pragma once

#include <string>

// Test transport controls; this header has no dependency on SDK declarations.
void expectRequest(const std::string& url, const std::string& response);
bool requestCompleted();
