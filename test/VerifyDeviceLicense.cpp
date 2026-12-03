#include <cstdlib>
#include <iostream>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 3 || !*argv[1] || !*argv[2]) {
        std::cout << "Usage: VerifyDeviceLicense DEVICE_ID DEVICE_TYPE\n";
        return argc == 1 ? 0 : 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY before verifying a device license.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me client(key);
        result = client.verify_device_license(argv[1], argv[2]);
        if (result == 0)
            std::cout << "Received a device license verification response.\n";
        else
            std::cerr << "Device license verification failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
