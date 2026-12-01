#include <cstdarg>
#include <iostream>
#include <string>
#include <vector>
#include <curl/curl.h>
#include <route4me.h>

namespace {
struct Transfer {
    std::string method = "GET";
    std::string url;
    std::string body;
    bool multipart = false;
};

Transfer pending;
std::vector<Transfer> sent;
std::string *response = nullptr;
long response_status = 200;
std::string location;
curl_mime *active_form = nullptr;
int released_forms = 0;

class TestClient : public CRoute4Me {
public:
    TestClient() : CRoute4Me("") {}
    using CRoute4Me::request;
};

bool test_form_lifetime()
{
    sent.clear();
    TestClient sdk;
    if (sdk.share_routes("route-1", "person@example.invalid") != 0 ||
        sent.size() != 1 || !sent.front().multipart || released_forms != 1)
        return false;

    Json::Value contact(Json::objectValue);
    contact["address_alias"] = "Warehouse";
    if (sdk.add_address_book_contacts(contact) != 0 || sent.size() != 2)
        return false;

    Json::Value received;
    return !sent.back().multipart && Json::Reader().parse(sent.back().body, received) &&
           received == contact;
}

bool test_put(long status, const char *target, const char *expected_method)
{
    sent.clear();
    response_status = status;
    location = target;
    Json::Value props(Json::objectValue), body(Json::objectValue);
    body["description"] = "Updated";
    TestClient sdk;
    const bool ok = sdk.request(CRoute4Me::REQ_PUT, "https://example.invalid/items/42", props, body);
    if (sent.empty() || sent.front().method != "PUT" || sent.front().body.empty())
        return false;
    if (!expected_method)
        return !ok && sent.size() == 1;
    if (ok && status == 200)
        return sent.size() == 1;
    if (!ok || sent.size() != 2 || sent.back().method != expected_method ||
        sent.back().url != target || sent.back().multipart)
        return false;
    return sent.back().method == "GET" ? sent.back().body.empty() : sent.back().body == sent.front().body;
}
} // namespace

extern "C" void __real_curl_easy_reset(CURL *);
extern "C" void __wrap_curl_easy_reset(CURL *handle)
{
    pending = Transfer{};
    response = nullptr;
    __real_curl_easy_reset(handle);
}

extern "C" void __real_curl_mime_free(curl_mime *);
extern "C" void __wrap_curl_mime_free(curl_mime *form)
{
    if (form && form == active_form) {
        active_form = nullptr;
        ++released_forms;
    }
    __real_curl_mime_free(form);
}

extern "C" CURLcode __wrap_curl_easy_setopt(CURL *, CURLoption option, ...)
{
    va_list args;
    va_start(args, option);
    switch (option) {
        case CURLOPT_URL:
            pending.url = va_arg(args, const char *);
            break;
        case CURLOPT_WRITEDATA:
            response = static_cast<std::string *>(va_arg(args, void *));
            break;
        case CURLOPT_CUSTOMREQUEST: {
            const char *verb = va_arg(args, const char *);
            if (verb)
                pending.method = verb;
            break;
        }
        case CURLOPT_HTTPGET:
            pending.method = "GET";
            break;
        case CURLOPT_POSTFIELDS: {
            const char *data = va_arg(args, const char *);
            pending.body = data ? data : "";
            if (pending.method == "GET")
                pending.method = "POST";
            break;
        }
        case CURLOPT_MIMEPOST:
            active_form = va_arg(args, curl_mime *);
            pending.multipart = active_form != nullptr;
            pending.method = "POST";
            break;
        default:
            break;
    }
    va_end(args);
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_getinfo(CURL *, CURLINFO info, ...)
{
    va_list args;
    va_start(args, info);
    if (info == CURLINFO_RESPONSE_CODE)
        *va_arg(args, long *) = response_status;
    else if (info == CURLINFO_REDIRECT_URL)
        *va_arg(args, char **) = location.empty() ? nullptr : location.data();
    va_end(args);
    return CURLE_OK;
}

extern "C" CURLcode __wrap_curl_easy_perform(CURL *)
{
    sent.push_back(pending);
    if (!response)
        return CURLE_WRITE_ERROR;
    *response = "{}";
    return CURLE_OK;
}

int main()
{
    CRoute4Me::init();
    // All transfers are intercepted by the linker. No sockets are opened.
    CRoute4Me::SHARE_SERVICE = "https://example.invalid/share";
    CRoute4Me::R4_ADDRESS_BOOK = "https://example.invalid/contacts";
    bool ok = test_form_lifetime();
    if (!ok)
        std::cerr << "Multipart state survived a completed request" << std::endl;

    const char *same = "https://EXAMPLE.invalid:443/results/42";
    struct Case { long status; const char *url; const char *method; };
    const Case cases[] = {
        {200, same, "PUT"}, {303, same, "GET"},
        {301, same, "PUT"}, {302, same, "PUT"},
        {307, same, "PUT"}, {308, same, "PUT"},
        {303, "https://other.invalid/results/42", nullptr},
        {307, "https://example.invalid:8443/results/42", nullptr},
        {308, "http://example.invalid/results/42", nullptr}
    };
    for (const Case& example : cases) {
        if (!test_put(example.status, example.url, example.method)) {
            std::cerr << "Unexpected PUT redirect behavior for case " << example.status << std::endl;
            ok = false;
        }
    }
    CRoute4Me::cleanup();
    return ok ? 0 : 1;
}
