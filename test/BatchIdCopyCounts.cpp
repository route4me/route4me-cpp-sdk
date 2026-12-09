#include "SimulatedCurl.h"
#include <route4me.h>

#include <iostream>
#include <string>
#include <unordered_set>

namespace {
std::unordered_set<const Json::Value*> inputIds;
std::size_t materializations = 0, materializedBytes = 0;
}

// Observe only asString() calls on the caller's ID objects. Count actual
// owned string results, including short strings that require no allocation.
extern "C" Json::String __real__ZNK4Json5Value8asStringB5cxx11Ev(const Json::Value*);
extern "C" Json::String __wrap__ZNK4Json5Value8asStringB5cxx11Ev(const Json::Value* value)
{
    auto result = __real__ZNK4Json5Value8asStringB5cxx11Ev(value);
    if (inputIds.contains(value)) {
        ++materializations;
        materializedBytes += result.size();
    }
    return result;
}

namespace {
bool run(CRoute4Me& sdk, unsigned count, const char* prefix, bool baseline)
{
    Json::Value ids(Json::arrayValue);
    std::size_t inputBytes = 0;
    for (unsigned i = 0; i < count; ++i) {
        const std::string id = prefix + std::to_string(i / 2);
        ids.append(id);
        inputBytes += id.size();
    }
    inputIds.clear();
    for (const auto& id : ids) inputIds.insert(&id);
    materializations = materializedBytes = 0;
    // A failed linker binding must not produce a false zero for the candidate.
    for (const auto& id : ids) {
        if (id.asString().empty()) return false;
    }
    if (materializations != count || materializedBytes != inputBytes) return false;

    for (bool update : {false, true}) {
        materializations = materializedBytes = 0;
        simulated_curl::response = update ? "[]" : R"({"status":true})";
        const auto before = simulated_curl::transfers;
        const int rc = update ? sdk.batch_update_orders_v5(ids, Json::Value(Json::objectValue))
                              : sdk.batch_delete_orders_v5(ids);
        if (rc != (count ? 0 : CRoute4Me::ERR_PARAM) ||
            simulated_curl::transfers != before + (count ? 1u : 0u) || !simulated_curl::detached() ||
            materializations != (baseline ? count : 0u) || materializedBytes != (baseline ? inputBytes : 0u))
            return false;
        std::cout << "action=" << (update ? "update" : "delete") << " ids=" << count << " input_bytes=" << inputBytes
                  << " id_string_results=" << materializations << " id_string_bytes=" << materializedBytes << '\n';
    }
    inputIds.clear();
    return true;
}
}

int main(int argc, char** argv)
{
    if (argc != 2) return 2;
    const std::string arm(argv[1]);
    if (arm != "baseline" && arm != "candidate") return 2;
    CRoute4Me::init();
    bool passed = true;
    {
        CRoute4Me client("fixture");
        for (unsigned count : {0u, 1u, 16u, 256u})
            passed = passed && run(client, count, "id-", arm == "baseline") &&
                     run(client, count, "fixture-order-identifier-", arm == "baseline");
    }
    CRoute4Me::cleanup();
    if (!passed) std::cerr << "Order ID materialization check failed\n";
    return passed ? 0 : 1;
}
