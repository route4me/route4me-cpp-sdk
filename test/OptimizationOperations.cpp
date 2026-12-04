#include "OptimizationRouteId.h"

#include <charconv>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>

namespace {
bool loadJson(const char* path, Json::Value& data, bool array = false)
{
    std::ifstream input(path);
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    return input && Json::parseFromStream(reader, input, &data, &errors) &&
           (array ? data.isArray() : data.isObject());
}
}

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool update = action == "update" && (argc == 4 || argc == 5);
    const bool add = action == "add-addresses" && (argc == 4 || argc == 5);
    const bool hybrid = action == "hybrid" && argc == 4;
    const bool depots = action == "hybrid-depots" && argc == 5 && *argv[2] &&
        (std::string_view(argv[4]) == "keep" || std::string_view(argv[4]) == "replace");
    const bool single = (action == "predict" || action == "remove" || action == "route-id" ||
                         action == "reoptimize") && argc == 3;
    if (!(update || add || hybrid || depots || single)) {
        std::cout << "Usage: OptimizationOperations update ID BODY.json [QUERY.json] |\n"
                  << "  add-addresses ID BODY.json [0|1] | reoptimize ID | remove IDS.json |\n"
                  << "  route-id ID | hybrid YYYY-MM-DD TIMEZONE_MINUTES | predict BODY.json\n"
                  << "  hybrid-depots OPTIMIZATION_ID DEPOTS.json keep|replace\n"
                  << "Set ROUTE4ME_API_KEY. Update, add-addresses, reoptimize and remove change optimization data.\n"
                  << "Route lookup makes one request with wait_for_final_state=1; it does not poll.\n";
        return argc == 1 ? 0 : 1;
    }
    if (!*argv[2]) {
        std::cerr << "Supply a nonempty ID, date or input filename.\n";
        return 1;
    }
    int timezone = 0;
    if (hybrid) {
        const std::string_view value(argv[3]);
        const auto parsed = std::from_chars(value.data(), value.data() + value.size(), timezone);
        if (parsed.ec != std::errc() || parsed.ptr != value.data() + value.size()) {
            std::cerr << "Supply an integer timezone offset in minutes.\n";
            return 1;
        }
    }
    Json::Value body(Json::objectValue), options(Json::objectValue);
    bool reoptimize = false;
    if (depots) {
        if (!loadJson(argv[3], body, true)) {
            std::cerr << "Supply a JSON array of depot addresses.\n";
            return 1;
        }
    } else if (update || add) {
        if (!loadJson(argv[3], body) || (add && !body["addresses"].isArray())) {
            std::cerr << "Supply a JSON object; add-addresses requires its addresses array.\n";
            return 1;
        }
        if (update && argc == 5 && !loadJson(argv[4], options)) {
            std::cerr << "Supply a JSON object of query options.\n";
            return 1;
        }
        if (add && argc == 5) {
            const std::string value(argv[4]);
            if (value != "0" && value != "1") {
                std::cerr << "The reoptimize flag must be 0 or 1.\n";
                return 1;
            }
            reoptimize = value == "1";
        }
    } else if (action == "predict" && !loadJson(argv[2], body)) {
        std::cerr << "Supply a JSON object with prediction parameters and addresses.\n";
        return 1;
    } else if (action == "remove") {
        Json::Value ids;
        if (!loadJson(argv[2], ids, true) || ids.empty()) {
            std::cerr << "Supply a nonempty JSON array of optimization IDs.\n";
            return 1;
        }
        for (const auto& id : ids) {
            if (!id.isString() || id.asString().empty()) {
                std::cerr << "Optimization IDs must be nonempty strings.\n";
                return 1;
            }
        }
        body["optimization_problem_ids"] = ids;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to run this example.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        std::string routeId;
        if (update) result = sdk.update_optimization(argv[2], body, options);
        else if (depots) result = sdk.add_hybrid_optimization_depots(argv[2], body, std::string_view(argv[4]) == "replace");
        else if (add) result = sdk.add_address_to_optimization(body, argv[2], reoptimize);
        else if (hybrid) result = sdk.get_hybrid_optimization(argv[2], timezone);
        else if (action == "predict") result = sdk.predict_optimization_time(body);
        else if (action == "remove") result = sdk.remove_optimization(body);
        else if (action == "reoptimize") result = sdk.reoptimize(argv[2]);
        else result = optimization_example::first_route_id(sdk, argv[2], routeId);
        if (result != 0)
            std::cerr << "Optimization request failed with SDK error " << result << '\n';
        else if (action == "route-id")
            std::cout << (routeId.empty() ? "No route ID was returned." : routeId) << '\n';
        else
            std::cout << Json::StyledWriter().write(sdk.get_json_resp());
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
