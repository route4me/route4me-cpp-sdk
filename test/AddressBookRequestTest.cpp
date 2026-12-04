#include "CurlRequestCapture.h"

#include <iostream>
#include <route4me.h>

static bool checkOwnedContact(CRoute4Me& sdk)
{
    Json::Value contact(Json::objectValue);
    contact["address_1"] = "10 Main St";
    contact["cached_lat"] = 38.25;
    contact["cached_lng"] = -77.125;
    contact["member_id"] = Json::Int64(5000000000LL);
    const auto original = contact;
    sdk.add_address_book_contacts(contact);
    if (capturedRequest.method != "POST" ||
        capturedRequest.url != std::string(CRoute4Me::R4_ADDRESS_BOOK) + "?api_key=test") {
        std::cerr << "Unexpected contact creation method or URL\n";
        return false;
    }
    // Compare the wire bytes directly so a JSON reader's signed/unsigned
    // choice for large positive integers cannot change the comparison.
    const std::string expected = R"({"address_1":"10 Main St","cached_lat":38.25,"cached_lng":-77.125,"member_id":5000000000})";
    return capturedRequest.payload == expected + "\n" && contact == original;
}

int main()
{
    if (std::string(CRoute4Me::Tolls) != "Tolls" || std::string(CRoute4Me::Highways) != "Highways") {
        std::cerr << "Incorrect avoidance token" << std::endl;
        return 1;
    }

    Json::Value changes(Json::objectValue);
    changes["address_alias"] = "Updated";
    CRoute4Me::init();
    bool created;
    {
        CRoute4Me sdk("test");
        created = checkOwnedContact(sdk);
        sdk.update_address_book_contacts("12345", changes);
    }
    CRoute4Me::cleanup();
    if (!created) {
        std::cerr << "Incorrect contact owner in address book creation request\n";
        return 1;
    }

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
