#include "CurlRequestCapture.h"

#include <algorithm>
#include <iostream>
#include <set>
#include <sstream>
#include <route4me.h>

namespace {
const std::string automaticEndpoint = "https://wh.route4me.com/modules/api/v5.0/automatic-territories";
const std::string territoriesEndpoint = "https://wh.route4me.com/modules/api/v5.0/territories";
const std::string legacyEndpoint = "https://route4me.com/api.v4/territory.php";

bool matches(const char* method, const std::string& endpoint,
             const std::set<std::string>& expected, const Json::Value& body = Json::Value())
{
    const std::string prefix = endpoint + "?";
    if (capturedRequest.method != method || !capturedRequest.url.starts_with(prefix))
        return false;
    std::set<std::string> fields;
    std::istringstream query(capturedRequest.url.substr(prefix.size()));
    std::string field;
    while (std::getline(query, field, '&')) {
        if (!fields.insert(field).second)
            return false;
    }
    if (fields != expected)
        return false;
    for (const char* header : {"Content-Type: application/json", "Accept: application/json"}) {
        if (std::find(capturedRequest.headers.begin(), capturedRequest.headers.end(), header) ==
            capturedRequest.headers.end())
            return false;
    }
    if (body.isNull())
        return capturedRequest.payload.empty();
    Json::Value actual;
    return Json::Reader().parse(capturedRequest.payload, actual) && actual == body;
}

Json::Value jobData()
{
    Json::Value data(Json::objectValue);
    data["addresses"] = Json::Value(Json::arrayValue);
    data["addresses"][0]["id"] = "stop-1";
    data["addresses"][0]["lat"] = 39.86374;
    data["addresses"][0]["lng"] = -86.199121;
    return data;
}

bool checkUpdate(CRoute4Me& sdk)
{
    Json::Value data(Json::objectValue);
    data["territory_name"] = "Updated area";
    data["territory_color"] = "ff0000";
    data["territory"]["type"] = "circle";
    data["territory"]["data"][0] = "37.569752822786455,-77.47833251953125";
    data["territory"]["data"][1] = "6000";
    const Json::Value original = data;
    capturedRequest = {};
    sdk.update_territory("territory &/1", data);
    return data == original && matches("PUT", legacyEndpoint,
        {"api_key=constructor%26key", "territory_id=territory%20%26%2F1"}, data);
}

bool checkCreate(CRoute4Me& sdk)
{
    Json::Value data = jobData();
    const Json::Value original = data;
    Json::Value expected = data;
    expected["mode"] = 0;
    expected["params"] = Json::Value(Json::arrayValue);
    capturedRequest = {};
    sdk.create_automatic_territories_job(data);
    bool passed = data == original && matches("POST", automaticEndpoint,
        {"api_key=constructor%26key"}, expected);

    data["mode"] = 1;
    data["params"] = Json::Value(Json::arrayValue);
    data["params"].append(2);
    data["params"].append("preserve-string");
    data["params"].append(Json::Value(Json::objectValue));
    const Json::Value withOptions = data;
    capturedRequest = {};
    sdk.create_automatic_territories_job(data);
    passed &= data == withOptions && matches("POST", automaticEndpoint,
        {"api_key=constructor%26key"}, withOptions);
    return passed;
}

bool checkJobsAndListing(CRoute4Me& sdk)
{
    bool passed = true;
    capturedRequest = {};
    sdk.get_automatic_territories_job_status("job /?&+#%");
    passed &= matches("GET", automaticEndpoint + "/job-tracker/status/job%20%2F%3F%26%2B%23%25",
        {"api_key=constructor%26key"});
    capturedRequest = {};
    sdk.get_automatic_territories_job_result("job /?&+#%");
    passed &= matches("GET", automaticEndpoint + "/job-tracker/result/job%20%2F%3F%26%2B%23%25",
        {"api_key=constructor%26key"});
    capturedRequest = {};
    sdk.get_automatic_territories_job_status("..");
    passed &= matches("GET", automaticEndpoint + "/job-tracker/status/%2E%2E",
        {"api_key=constructor%26key"});
    capturedRequest = {};
    sdk.get_territories();
    passed &= matches("GET", territoriesEndpoint,
        {"api_key=constructor%26key", "addresses=1"});
    capturedRequest = {};
    sdk.get_territories(false);
    passed &= matches("GET", territoriesEndpoint,
        {"api_key=constructor%26key", "addresses=0"});

    // The existing list method retains its endpoint and request headers.
    capturedRequest = {};
    sdk.get_all_territories();
    passed &= capturedRequest.method == "GET" && capturedRequest.payload.empty() &&
        capturedRequest.headers.empty() &&
        capturedRequest.url == legacyEndpoint + "?api_key=constructor%26key";
    return passed;
}

template <class Call>
bool rejects(CRoute4Me& sdk, Call call, int expected)
{
    capturedRequest = {};
    return call() == expected && sdk.get_err_code() == expected &&
        !sdk.get_err_msg().empty() && capturedRequest.url.empty();
}

bool checkInvalidInputs(CRoute4Me& sdk)
{
    const Json::Value object(Json::objectValue), array(Json::arrayValue);
    bool passed = rejects(sdk, [&] { return sdk.update_territory(nullptr, object); }, CRoute4Me::ERR_PARAM);
    passed &= rejects(sdk, [&] { return sdk.update_territory("", object); }, CRoute4Me::ERR_PARAM);
    passed &= rejects(sdk, [&] { return sdk.update_territory("id", array); }, CRoute4Me::ERR_PARAM_TP);
    passed &= rejects(sdk, [&] { return sdk.create_automatic_territories_job(array); }, CRoute4Me::ERR_PARAM_TP);
    passed &= rejects(sdk, [&] { return sdk.create_automatic_territories_job(object); }, CRoute4Me::ERR_PARAM);
    passed &= rejects(sdk, [&] { return sdk.get_automatic_territories_job_status(nullptr); }, CRoute4Me::ERR_PARAM);
    passed &= rejects(sdk, [&] { return sdk.get_automatic_territories_job_status(""); }, CRoute4Me::ERR_PARAM);
    passed &= rejects(sdk, [&] { return sdk.get_automatic_territories_job_result(nullptr); }, CRoute4Me::ERR_PARAM);
    passed &= rejects(sdk, [&] { return sdk.get_automatic_territories_job_result(""); }, CRoute4Me::ERR_PARAM);

    Json::Value data = jobData();
    data["addresses"] = "wrong";
    passed &= rejects(sdk, [&] { return sdk.create_automatic_territories_job(data); }, CRoute4Me::ERR_PARAM_TP);
    data = jobData();
    data["mode"] = "wrong";
    passed &= rejects(sdk, [&] { return sdk.create_automatic_territories_job(data); }, CRoute4Me::ERR_PARAM_TP);
    data = jobData();
    data["params"] = object;
    passed &= rejects(sdk, [&] { return sdk.create_automatic_territories_job(data); }, CRoute4Me::ERR_PARAM_TP);
    data = jobData();
    data["addresses"][0] = "wrong";
    passed &= rejects(sdk, [&] { return sdk.create_automatic_territories_job(data); }, CRoute4Me::ERR_PARAM_TP);
    for (const char* field : {"id", "lat", "lng"}) {
        data = jobData();
        data["addresses"][0].removeMember(field);
        passed &= rejects(sdk, [&] { return sdk.create_automatic_territories_job(data); }, CRoute4Me::ERR_PARAM_TP);
    }
    return passed;
}
} // namespace

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("constructor&key");
        passed = checkUpdate(sdk);
        passed &= checkCreate(sdk);
        passed &= checkJobsAndListing(sdk);
        passed &= checkInvalidInputs(sdk);
        passed &= checkUpdate(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed)
        std::cerr << "Territory request contract or validation is incorrect\n";
    return passed ? 0 : 1;
}
