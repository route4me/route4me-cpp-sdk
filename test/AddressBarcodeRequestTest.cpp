#include "CurlRequestCapture.h"

#include <iostream>
#include <set>
#include <sstream>
#include <route4me.h>

namespace {
const std::string endpoint = "https://wh.route4me.com/modules/api/v5.0/address-barcodes?";
const std::set<std::string> authentication = {"api_key=barcode%26key"};

bool matches(const char* method, const std::set<std::string>& query,
             const Json::Value& expectedBody = Json::Value())
{
    const std::vector<std::string> headers = {"Content-Type: application/json", "Accept: application/json"};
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

bool checkGet(CRoute4Me& sdk)
{
    Json::Value query(Json::objectValue);
    query["route_id"] = "route +&?/";
    query["route_destination_id"] = Json::Int64(5000000000LL);
    query["limit"] = 25;
    query["cursor"] = "next+/=?&";
    query["api_key"] = "ignored";
    query["extension"] = "custom value";
    const Json::Value original = query;
    for (int attempt = 0; attempt < 2; ++attempt) {
        capturedRequest = {};
        sdk.get_address_barcodes(query);
        if (query != original || !matches("GET", {"api_key=barcode%26key", "route_id=route%20%2B%26%3F%2F",
            "route_destination_id=5000000000", "limit=25", "cursor=next%2B%2F%3D%3F%26",
            "extension=custom%20value"}))
            return false;
    }
    for (const auto& cursor : {Json::Value(), Json::Value("")}) {
        Json::Value firstPage(Json::objectValue);
        firstPage["route_id"] = "route-1";
        firstPage["cursor"] = cursor;
        const Json::Value originalPage = firstPage;
        capturedRequest = {};
        sdk.get_address_barcodes(firstPage);
        if (firstPage != originalPage || !matches("GET", {"api_key=barcode%26key", "route_id=route-1"}))
            return false;
    }
    Json::Value numeric(Json::objectValue);
    numeric["extension"] = 1e31;
    const Json::Value originalNumeric = numeric;
    capturedRequest = {};
    sdk.get_address_barcodes(numeric);
    return numeric == originalNumeric && capturedRequest.url.find("extension=") != std::string::npos &&
        capturedRequest.url.find("%2B") != std::string::npos && capturedRequest.url.find('+') == std::string::npos;
}

bool checkSave(CRoute4Me& sdk)
{
    Json::Value data(Json::objectValue);
    data["route_id"] = "route-1";
    data["route_destination_id"] = Json::Int64(5000000000LL);
    data["barcodes"][0]["barcode"] = "Package \"one\" & two";
    data["barcodes"][0]["lat"] = -33.9;
    data["barcodes"][0]["lng"] = 151.2;
    data["barcodes"][0]["timestamp_date"] = Json::Int64(5000000000LL);
    data["barcodes"][0]["timestamp_utc"] = Json::Int64(5000000000LL);
    data["barcodes"][0]["scanned_at"] = "2026-12-03 12:00:00";
    data["barcodes"][0]["scan_type"] = "QR-code";
    data["barcodes"][0]["extension"]["nullable"] = Json::Value();
    data["barcodes"][1]["barcode"] = "Package three";
    data["extension"]["enabled"] = false;
    const Json::Value original = data;
    capturedRequest = {};
    sdk.save_address_barcodes(data);
    if (data != original || !matches("POST", authentication, data))
        return false;
    capturedRequest = {};
    sdk.get_address_barcodes(Json::Value(Json::objectValue));
    if (!matches("GET", authentication))
        return false;
    capturedRequest = {};
    sdk.get_address_book_contacts("42");
    return capturedRequest.method == "GET" && capturedRequest.payload.empty() &&
        capturedRequest.headers.empty() && capturedRequest.url ==
        "https://www.route4me.com/api.v4/address_book.php?address_id=42&api_key=barcode%26key";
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
        if (!rejected(sdk, sdk.get_address_barcodes(value), CRoute4Me::ERR_SYNTAX) ||
            !rejected(sdk, sdk.save_address_barcodes(value), CRoute4Me::ERR_SYNTAX))
            return false;
    }
    for (const char* field : {"route_id", "route_destination_id", "limit", "cursor", "extension"}) {
        Json::Value query(Json::objectValue);
        query[field] = Json::Value(Json::arrayValue);
        capturedRequest = {};
        if (!rejected(sdk, sdk.get_address_barcodes(query), CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    for (const auto& value : {Json::Value(-1), Json::Value(1.5), Json::Value("10"), Json::Value(true)}) {
        Json::Value query(Json::objectValue);
        query["limit"] = value;
        capturedRequest = {};
        if (!rejected(sdk, sdk.get_address_barcodes(query), CRoute4Me::ERR_PARAM_TP))
            return false;
    }
    sdk.get_address_barcodes(Json::Value(Json::objectValue));
    return matches("GET", authentication);
}
} // namespace

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("barcode&key");
        passed = checkGet(sdk) && checkSave(sdk) && checkInvalid(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Address barcode request, preservation or validation check failed.\n";
    return passed ? 0 : 1;
}
