#pragma once

#include <json/json.h>
#include <cstddef>

namespace response_ownership {
struct Counts {
    std::size_t copy_null = 0, copy_value = 0, move_null = 0, move_value = 0;
};

// Only assignments directly referenced by the executable/static SDK, whose
// destination is this response member, are observed. Dependency internals are
// not interposed. No counter infers the number of bytes copied inside JsonCpp.
void begin(const Json::Value& response) noexcept;
void finish() noexcept;
const Counts& totals() noexcept;
bool calibrate();
}
