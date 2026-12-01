#include <route4me.h>

int main()
{
    Json::Value list(Json::arrayValue);
    CAddressArray addresses(list);
    Json::Value address(Json::objectValue);
    address["address"] = "Example Street";
    address["lat"] = 10.0;
    if (addresses.add_address(address)) {
        return 1;
    }
    address["lng"] = 20.0;
    return addresses.add_address(address) ? 0 : 1;
}
