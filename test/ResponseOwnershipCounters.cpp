#include "ResponseOwnershipCounters.h"
#include <utility>

namespace response_ownership {
namespace {
const Json::Value* destination = nullptr;
Counts counts;
}
void begin(const Json::Value& response) noexcept { destination = &response; }
void finish() noexcept { destination = nullptr; }
const Counts& totals() noexcept { return counts; }

void completed(const Json::Value* target, bool is_null, bool moved) noexcept
{
    if (target != destination) return;
    if (moved) ++(is_null ? counts.move_null : counts.move_value);
    else ++(is_null ? counts.copy_null : counts.copy_value);
}

bool calibrate()
{
    Json::Value target, source(Json::objectValue), unrelated;
    source["synthetic"] = true;
    begin(target);
    unrelated = source; // Must not contribute to the selected destination.
    target = source;
    target = Json::Value(source);
    const Json::Value empty;
    target = empty;
    target = Json::Value();
    finish();
    const bool valid = counts.copy_value == 1 && counts.move_value == 1 &&
                       counts.copy_null == 1 && counts.move_null == 1;
    counts = {};
    return valid;
}
}

// JsonCpp 1.9.8 declares these two operators out of line. The hosted x86-64
// Linux build uses their Itanium ABI names; calibration fails if wrapping stops
// observing either overload. Complete the real operation before counting it.
extern "C" Json::Value& __real__ZN4Json5ValueaSERKS0_(Json::Value*, const Json::Value&);
extern "C" Json::Value& __wrap__ZN4Json5ValueaSERKS0_(Json::Value* target, const Json::Value& source)
{
    const bool is_null = source.isNull();
    Json::Value& result = __real__ZN4Json5ValueaSERKS0_(target, source);
    response_ownership::completed(target, is_null, false);
    return result;
}

extern "C" Json::Value& __real__ZN4Json5ValueaSEOS0_(Json::Value*, Json::Value&&) noexcept;
extern "C" Json::Value& __wrap__ZN4Json5ValueaSEOS0_(Json::Value* target, Json::Value&& source) noexcept
{
    const bool is_null = source.isNull();
    Json::Value& result = __real__ZN4Json5ValueaSEOS0_(target, std::move(source));
    response_ownership::completed(target, is_null, true);
    return result;
}
