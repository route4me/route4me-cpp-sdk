#include <cstdarg>
#include <iostream>
#include <string>
#include <curl/curl.h>
#include <route4me.h>

static std::string method;
static std::string payload;
static std::string url;

extern "C" CURLcode __wrap_curl_easy_setopt(CURL *, CURLoption option, ...)
{
    va_list args;
    va_start(args, option);
    if (option == CURLOPT_CUSTOMREQUEST)
        method = va_arg(args, const char *);
    else if (option == CURLOPT_POSTFIELDS)
        payload = va_arg(args, const char *);
    else if (option == CURLOPT_URL)
        url = va_arg(args, const char *);
    va_end(args);
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_perform(CURL *)
{
    return CURLE_OK;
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
    {
        CRoute4Me sdk("test");
        sdk.update_address_book_contacts("12345", changes);
    }
    CRoute4Me::cleanup();

    const std::string endpoint = std::string(CRoute4Me::R4_ADDRESS_BOOK) + "?";
    Json::Value body;
    if (method != "PUT" || url.compare(0, endpoint.size(), endpoint) != 0 ||
        url.find("address_id=12345") == std::string::npos ||
        !Json::Reader().parse(payload, body) || body != changes) {
        std::cerr << "Incorrect address book update request" << std::endl;
        return 1;
    }
    return 0;
}
