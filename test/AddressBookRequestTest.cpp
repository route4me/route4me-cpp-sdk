#include "CurlRequestCapture.h"

#include <iostream>
#include <route4me.h>

int main()
{
    if (std::string(CRoute4Me::Tolls) != "Tolls" || std::string(CRoute4Me::Highways) != "Highways") {
        std::cerr << "Incorrect avoidance token" << std::endl;
        return 1;
    }

    Json::Value changes(Json::objectValue);
    changes["address_alias"] = "Updated";
    CRoute4Me::init();
    {
        CRoute4Me sdk("test");
        sdk.update_address_book_contacts("12345", changes);
    }
    CRoute4Me::cleanup();

    const std::string endpoint = std::string(CRoute4Me::R4_ADDRESS_BOOK) + "?";
    Json::Value body;
    if (capturedRequest.method != "PUT" || capturedRequest.url.compare(0, endpoint.size(), endpoint) != 0 ||
        capturedRequest.url.find("address_id=12345") == std::string::npos ||
        !Json::Reader().parse(capturedRequest.payload, body) || body != changes) {
        std::cerr << "Incorrect address book update request" << std::endl;
        return 1;
    }
    return 0;
}
