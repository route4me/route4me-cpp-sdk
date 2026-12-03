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
    std::vector<std::string> headers;
    bool multipart = false;
};

Transfer pending;
std::vector<Transfer> sent;
std::string custom_method;
std::string transfer_method = "GET";
void *response = nullptr;
curl_write_callback response_callback = nullptr;
CURLcode transfer_result = CURLE_OK;
long response_status = 200;
std::string location;
curl_mime *active_form = nullptr;
curl_mime *attached_form = nullptr;
int released_forms = 0;
bool freed_attached_form = false;
curl_slist *attached_headers = nullptr;
int released_headers = 0;
bool freed_attached_headers = false;
CURLcode header_option_result = CURLE_OK;

class TestClient : public CRoute4Me {
public:
    TestClient() : CRoute4Me("") {}
    using CRoute4Me::request;
};

bool json_request_is_isolated(TestClient& sdk)
{
    const auto before = sent.size();
    Json::Value contact(Json::objectValue);
    contact["address_alias"] = "Warehouse";
    if (sdk.add_address_book_contacts(contact) != 0 || sent.size() != before + 1)
        return false;

    Json::Value received;
    return sent.back().method == "POST" && !sent.back().multipart &&
           Json::Reader().parse(sent.back().body, received) && received == contact &&
           active_form == nullptr && attached_form == nullptr && !freed_attached_form;
}

bool test_form_lifetime()
{
    sent.clear();
    TestClient sdk;
    Member member;
    member.email = "member@example.invalid";
    member.password1 = "test-password";
    member.format = "json";

    // Each share and authentication must release its form before returning,
    // including after a failed transfer on a reused client.
    for (bool fail : {false, false, true}) {
        for (bool authenticate : {false, true}) {
            const auto before = sent.size();
            const int previously_released = released_forms;
            transfer_result = fail ? CURLE_COULDNT_CONNECT : CURLE_OK;
            const int result = authenticate
                ? sdk.authenticate_user(&member)
                : sdk.share_routes("route-1", "person@example.invalid");
            transfer_result = CURLE_OK;
            if (result != (fail ? CRoute4Me::ERR_CURL_RESP : 0) ||
                sent.size() != before + 1 || sent.back().method != "POST" ||
                !sent.back().multipart || released_forms != previously_released + 1 ||
                active_form != nullptr || attached_form != nullptr || freed_attached_form)
                return false;
            if (!json_request_is_isolated(sdk))
                return false;
        }
    }
    return true;
}

bool test_header_lifetime()
{
    TestClient sdk;
    const std::vector<std::string> expected = {"Content-Type: application/json", "Accept: application/json"};
    // Cover successful transfer, transfer failure, and failure while attaching headers.
    for (int failure = 0; failure < 3; ++failure) {
        const auto before = sent.size();
        const int released_before = released_headers;
        transfer_result = failure == 1 ? CURLE_COULDNT_CONNECT : CURLE_OK;
        header_option_result = failure == 2 ? CURLE_BAD_FUNCTION_ARGUMENT : CURLE_OK;
        const int result = sdk.log_activity("route-1", "user_message", "test message");
        transfer_result = CURLE_OK;
        header_option_result = CURLE_OK;
        if (result != (failure ? CRoute4Me::ERR_CURL_RESP : 0) ||
            sent.size() != before + (failure == 2 ? 0 : 1) ||
            released_headers != released_before + 1 || attached_headers || freed_attached_headers)
            return false;
        if (failure != 2 && sent.back().headers != expected)
            return false;
        if (sdk.get_activities_by_type("user_message") != 0 || !sent.back().headers.empty())
            return false;
    }
    return true;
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
    custom_method.clear();
    transfer_method = "GET";
    response = nullptr;
    response_callback = nullptr;
    attached_form = nullptr;
    attached_headers = nullptr;
    __real_curl_easy_reset(handle);
}

extern "C" void __real_curl_mime_free(curl_mime *);
extern "C" void __wrap_curl_mime_free(curl_mime *form)
{
    if (form && form == active_form) {
        freed_attached_form = freed_attached_form || attached_form == form;
        active_form = nullptr;
        ++released_forms;
    }
    __real_curl_mime_free(form);
}

extern "C" CURLcode __wrap_curl_easy_setopt(CURL *, CURLoption option, ...)
{
    va_list args;
    va_start(args, option);
    CURLcode option_result = CURLE_OK;
    switch (option) {
        case CURLOPT_URL:
            pending.url = va_arg(args, const char *);
            break;
        case CURLOPT_WRITEDATA:
            response = va_arg(args, void *);
            break;
        case CURLOPT_WRITEFUNCTION:
            response_callback = va_arg(args, curl_write_callback);
            break;
        case CURLOPT_CUSTOMREQUEST: {
            const char *verb = va_arg(args, const char *);
            custom_method = verb ? verb : "";
            break;
        }
        case CURLOPT_HTTPGET:
            if (va_arg(args, long)) {
                transfer_method = "GET";
                pending.body.clear();
            }
            break;
        case CURLOPT_POST:
            transfer_method = va_arg(args, long) ? "POST" : "GET";
            break;
        case CURLOPT_POSTFIELDS: {
            const char *data = va_arg(args, const char *);
            pending.body = data ? data : "";
            transfer_method = "POST";
            break;
        }
        case CURLOPT_MIMEPOST:
            active_form = va_arg(args, curl_mime *);
            attached_form = active_form;
            pending.multipart = active_form != nullptr;
            if (active_form)
                transfer_method = "POST";
            break;
        case CURLOPT_HTTPHEADER:
            attached_headers = va_arg(args, curl_slist *);
            pending.headers.clear();
            for (auto *header = attached_headers; header; header = header->next)
                pending.headers.emplace_back(header->data);
            option_result = header_option_result;
            break;
        default:
            break;
    }
    pending.method = custom_method.empty() ? transfer_method : custom_method;
    va_end(args);
    return option_result;
}

extern "C" void __real_curl_slist_free_all(curl_slist *);
extern "C" void __wrap_curl_slist_free_all(curl_slist *headers)
{
    if (headers) {
        freed_attached_headers = freed_attached_headers || headers == attached_headers;
        ++released_headers;
    }
    __real_curl_slist_free_all(headers);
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
    if (transfer_result != CURLE_OK)
        return transfer_result;
    if (!response || !response_callback)
        return CURLE_WRITE_ERROR;
    char body[] = "{}";
    return response_callback(body, 1, 2, response) == 2 ? CURLE_OK : CURLE_WRITE_ERROR;
}

int main()
{
    CRoute4Me::init();
    // All transfers are intercepted by the linker. No sockets are opened.
    CRoute4Me::SHARE_SERVICE = "https://example.invalid/share";
    CRoute4Me::AUTHENTICATION_SERVICE = "https://example.invalid/authenticate";
    CRoute4Me::R4_ADDRESS_BOOK = "https://example.invalid/contacts";
    bool ok = test_form_lifetime();
    if (!ok)
        std::cerr << "Multipart state or ownership survived a completed or failed request" << std::endl;
    if (!test_header_lifetime()) {
        std::cerr << "JSON headers remained attached, leaked, or changed a legacy request" << std::endl;
        ok = false;
    }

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
