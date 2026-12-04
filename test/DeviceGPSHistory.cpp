#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 3 || std::string_view(argv[1]) != "get" || !*argv[2]) {
        std::cout << "Usage: DeviceGPSHistory get VEHICLE_ID\n"
                  << "Set ROUTE4ME_API_KEY to request the documented v5 /gps JSON read.\n";
        return argc == 1 ? 0 : 2;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "ROUTE4ME_API_KEY is required\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        result = sdk.get_device_tracking_history_v5(argv[2]);
        if (result == 0) std::cout << sdk.get_json_resp().toStyledString();
        else std::cerr << "Device GPS history request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
