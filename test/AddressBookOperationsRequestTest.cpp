#include "CurlRequestCapture.h"

#include <iostream>
#include <set>
#include <sstream>
#include <route4me.h>

namespace {
const std::string endpoint = "https://www.route4me.com/api.v4/address_book.php?";
const std::set<std::string> authentication = {"api_key=test%26key"};

bool matches(const char* method, const std::set<std::string>& query,
             const Json::Value& expectedBody = Json::Value(), bool jsonHeaders = true)
{
    const std::vector<std::string> headers = jsonHeaders ?
        std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} :
        std::vector<std::string>{};
    if (capturedRequest.method != method || !capturedRequest.url.starts_with(endpoint) ||
        capturedRequest.headers != headers)
        return false;
    std::set<std::string> actualQuery;
    std::istringstream input(capturedRequest.url.substr(endpoint.size()));
    std::string field;
    while (std::getline(input, field, '&')) {
        if (!actualQuery.insert(field).second)
            return false;
    }
    if (actualQuery != query)
        return false;
    if (expectedBody.isNull())
        return capturedRequest.payload.empty();
    Json::Value body;
    std::istringstream payload(capturedRequest.payload);
    std::string errors;
    return Json::parseFromStream(Json::CharReaderBuilder(), payload, &body, &errors) && body == expectedBody;
}

bool checkSearch(CRoute4Me& sdk)
{
    Json::Value filters(Json::objectValue);
    filters["query"] = "Depot + &?#";
    filters["fields"] = "address_id,address_alias";
    filters["display"] = "unrouted";
    filters["offset"] = Json::Int64(5000000000LL);
    filters["limit"] = 25;
    filters["extension"] = "custom value";
    filters["api_key"] = "ignored";
    const Json::Value original = filters;
    for (int attempt = 0; attempt < 2; ++attempt) {
        capturedRequest = {};
        sdk.search_address_book_contacts(filters);
        if (filters != original || !matches("GET", {"api_key=test%26key", "query=Depot%20%2B%20%26%3F%23",
            "fields=address_id%2Caddress_alias", "display=unrouted", "offset=5000000000", "limit=25",
            "extension=custom%20value"}))
            return false;
    }
    Json::Value page(Json::objectValue);
    page["offset"] = 0;
    page["limit"] = 50;
    capturedRequest = {};
    sdk.search_address_book_contacts(page);
    if (!matches("GET", {"api_key=test%26key", "offset=0", "limit=50"}))
        return false;
    capturedRequest = {};
    sdk.search_address_book_contacts(Json::Value(Json::objectValue));
    if (!matches("GET", authentication))
        return false;
    Json::Value numeric(Json::objectValue);
    numeric["extension"] = 1e31;
    const Json::Value numericOriginal = numeric;
    capturedRequest = {};
    sdk.search_address_book_contacts(numeric);
    return numeric == numericOriginal && capturedRequest.url.find("extension=") != std::string::npos &&
        capturedRequest.url.find("%2B") != std::string::npos && capturedRequest.url.find('+') == std::string::npos;
}

bool checkBulkDelete(CRoute4Me& sdk)
{
    Json::Value ids(Json::arrayValue);
    ids.append("contact&one");
    ids.append(Json::Int64(5000000000LL));
    ids.append(Json::UInt64(18446744073709551615ULL));
    const Json::Value original = ids;
    Json::Value expected(Json::objectValue);
    expected["address_ids"] = ids;
    capturedRequest = {};
    sdk.remove_address_book_contacts_by_ids(ids);
    if (ids != original || !matches("DELETE", authentication, expected))
        return false;
    ids.resize(1);
    expected["address_ids"] = ids;
    capturedRequest = {};
    sdk.remove_address_book_contacts_by_ids(ids);
    return matches("DELETE", authentication, expected);
}

bool checkLegacy(CRoute4Me& sdk)
{
    capturedRequest = {};
    sdk.get_address_book_contacts("12&34");
    if (!matches("GET", {"api_key=test%26key", "address_id=12%2634"}, Json::Value(), false))
        return false;
    Json::Value changes(Json::objectValue);
    changes["address_alias"] = "Receiving \"desk\"";
    changes["custom_data"]["reference"] = Json::Int64(5000000000LL);
    const Json::Value original = changes;
    capturedRequest = {};
    sdk.update_address_book_contacts("12&34", changes);
    if (changes != original ||
        !matches("PUT", {"api_key=test%26key", "address_id=12%2634"}, changes, false))
        return false;
    capturedRequest = {};
    sdk.remove_address_book_contacts("12&34");
    if (!matches("DELETE", {"api_key=test%26key", "address_id=12%2634"}, Json::Value(), false))
        return false;
    capturedRequest = {};
    sdk.get_address_book_contacts_by_text("Town & Road");
    if (!matches("GET", {"api_key=test%26key", "limit=10", "offset=0", "query=Town%20%26%20Road"},
                 Json::Value(), false))
        return false;
    capturedRequest = {};
    sdk.get_address_book_contacts();
    return matches("GET", {"api_key=test%26key", "limit=10", "offset=0"}, Json::Value(), false);
}

bool rejected(CRoute4Me& sdk, int result, int expected)
{
    return result == expected && sdk.get_err_code() == expected && !sdk.get_err_msg().empty() &&
        capturedRequest.url.empty();
}

bool checkInvalid(CRoute4Me& sdk)
{
    for (const auto& value : {Json::Value(), Json::Value("text"), Json::Value(Json::arrayValue)}) {
        capturedRequest = {};
        if (!rejected(sdk, sdk.search_address_book_contacts(value), CRoute4Me::ERR_SYNTAX))
            return false;
    }
    for (const char* field : {"query", "fields", "display", "offset", "limit", "extension"}) {
        Json::Value filters(Json::objectValue);
        filters[field] = Json::Value(Json::arrayValue);
        capturedRequest = {};
        if (!rejected(sdk, sdk.search_address_book_contacts(filters), CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    for (const char* field : {"offset", "limit"}) {
        for (const auto& value : {Json::Value(-1), Json::Value(1.5), Json::Value("10"), Json::Value(true)}) {
            Json::Value filters(Json::objectValue);
            filters[field] = value;
            capturedRequest = {};
            if (!rejected(sdk, sdk.search_address_book_contacts(filters), CRoute4Me::ERR_PARAM_TP))
                return false;
        }
    }
    for (const auto& value : {Json::Value(), Json::Value("123"), Json::Value(Json::objectValue)}) {
        capturedRequest = {};
        if (!rejected(sdk, sdk.remove_address_book_contacts_by_ids(value), CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    capturedRequest = {};
    if (!rejected(sdk, sdk.remove_address_book_contacts_by_ids(Json::Value(Json::arrayValue)), CRoute4Me::ERR_PARAM))
        return false;
    for (const auto& value : {Json::Value(), Json::Value(""), Json::Value(true), Json::Value(1.5),
                              Json::Value(Json::objectValue), Json::Value(Json::arrayValue)}) {
        Json::Value ids(Json::arrayValue);
        ids.append(value);
        capturedRequest = {};
        if (!rejected(sdk, sdk.remove_address_book_contacts_by_ids(ids), CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    sdk.search_address_book_contacts(Json::Value(Json::objectValue));
    return matches("GET", authentication);
}
} // namespace

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("test&key");
        passed = checkSearch(sdk) && checkBulkDelete(sdk) && checkLegacy(sdk) && checkInvalid(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Address book request contract, compatibility or validation check failed.\n";
    return passed ? 0 : 1;
}
