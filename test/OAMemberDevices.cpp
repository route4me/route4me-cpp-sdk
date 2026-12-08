#include <charconv>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool all = action == "list" && (argc == 2 || argc == 3);
    const bool member = action == "member" && (argc == 3 || argc == 4);
    const bool device = action == "device" && (argc == 3 || argc == 4);
    const bool track = action == "track" && argc == 3;
    const bool stop = action == "stop" && argc == 4;
    if (!all && !member && !device && !track && !stop) {
        std::cout << "Usage: OAMemberDevices list [FILTERS.json] | member MEMBER_ID [FILTERS.json] | device DEVICE_ID [FILTERS.json]\n"
                  << "  track DEVICE_ID | stop DEVICE_ID STOP_TIMESTAMP\n"
                  << "Set ROUTE4ME_API_KEY for the selected read.\n";
        return argc == 1 ? 0 : 2;
    }

    Json::Int64 member_id = 0;
    if (member) {
        const std::string_view input(argv[2]);
        const auto end = input.data() + input.size();
        const auto parsed = std::from_chars(input.data(), end, member_id);
        if (parsed.ec != std::errc() || parsed.ptr != end) {
            std::cerr << "Supply an integer member ID.\n";
            return 2;
        }
    }
    if ((device || track || stop) && !*argv[2]) {
        std::cerr << "Supply a device ID.\n";
        return 2;
    }
    if (stop && !*argv[3]) {
        std::cerr << "Supply a stop timestamp.\n";
        return 2;
    }
    Json::Value filters(Json::objectValue);
    if ((all && argc == 3) || ((member || device) && argc == 4)) {
        std::ifstream input(argv[argc - 1]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &filters, &errors) || !filters.isObject()) {
            std::cerr << "The filter file must contain one JSON object.\n";
            return 2;
        }
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY for this request.\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (all) result = sdk.get_oa_user_member_devices(filters);
        else if (member) result = sdk.get_oa_member_devices(member_id, filters);
        else if (device) result = sdk.get_oa_member_device(argv[2], filters);
        else if (stop) result = sdk.get_oa_member_device_stop(argv[2], argv[3]);
        else result = sdk.get_oa_member_device_track(argv[2]);

        if (result != 0)
            std::cerr << "OA device request failed with SDK error " << result << '\n';
        else {
            const auto& reply = sdk.get_json_resp();
            if (track) std::cout << "Track points returned: " << reply.size() << '\n';
            else if (stop) std::cout << "Device stop retrieved.\n";
            else std::cout << "Devices returned: " << reply["data"].size() << '\n';
        }
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
