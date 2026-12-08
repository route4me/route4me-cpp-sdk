#include "SimulatedCurl.h"
#include <iostream>
#include <string>
#include <utility>
#include <vector>
#include <route4me.h>

namespace {
using namespace simulated_curl;
using Fields = std::vector<std::pair<std::string, std::string>>;
Fields files, texts;
std::string partName, failPart;
curl_mimepart* namedPart = nullptr;
bool freedWhileAttached = false;
const std::string path = "sample directory/team & notes.csv";
#define CHECK(condition) do { if (!(condition)) { std::cerr << "Team upload check failed at line " << __LINE__ << '\n'; return false; } } while (false)

class UploadClient : public CRoute4Me {
public:
    using CRoute4Me::CRoute4Me;
    const std::string& raw() const { return m_raw_resp; }
};

bool matchesTeamUpload(const Fields& expectedTexts)
{
    CHECK(captured.url == "https://wh.route4me.com/modules/api/v5.0/team/files?api_key=key%26value");
    CHECK(captured.method == "POST" && captured.payload.empty() && usedMime);
    CHECK(captured.headers == std::vector<std::string>{"Accept: application/json"});
    CHECK(files == (Fields{{"upload_file", path}}) && texts == expectedTexts);
    CHECK(!usedVerbose && !usedHeaderCallback && detached() && !freedWhileAttached);
    return true;
}

bool requests(UploadClient& sdk)
{
    const auto before = transfers;
    response = R"("file-reference")";
    CHECK(sdk.upload_team_file(path) == 0 && matchesTeamUpload({}));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp() == "file-reference");

    response = R"({"id":5000000000,"tags":[],"extra":null})";
    status = 201;
    CHECK(sdk.upload_team_file(path, "") == 0 && matchesTeamUpload({{"tags", ""}}));
    CHECK(sdk.get_raw_resp() == response && sdk.get_json_resp().isMember("extra"));
    CHECK(sdk.get_json_resp()["id"].asInt64() == 5000000000LL);

    const std::string tags("a\0b, &+\xc3\xa9", 9);
    CHECK(sdk.upload_team_file(path, tags) == 0 && matchesTeamUpload({{"tags", tags}}));
    const std::string previous = sdk.raw();
    response = R"("new-reference")";
    CHECK(sdk.upload_team_file(sdk.raw(), sdk.raw()) == 0);
    CHECK(files == (Fields{{"upload_file", previous}}) && texts == (Fields{{"tags", previous}}));
    CHECK(transfers == before + 4);
    return true;
}

bool failuresAndReuse(CRoute4Me& sdk)
{
    const auto before = transfers;
    CRoute4Me noKey("");
    CHECK(noKey.upload_team_file(path) == CRoute4Me::ERR_PARAM);
    CHECK(sdk.upload_team_file("") == CRoute4Me::ERR_PARAM);
    CHECK(sdk.upload_team_file(std::string("a\0b", 3), "tag") == CRoute4Me::ERR_PARAM);
    for (const char* name : {"upload_file", "tags"}) {
        failPart = name;
        CHECK(sdk.upload_team_file(path, "tag") == CRoute4Me::ERR_CURL);
        CHECK(sdk.get_raw_resp().empty() && sdk.get_json_resp().isNull() && detached());
    }
    failPart.clear();
    CHECK(transfers == before && !freedWhileAttached);

    transferResult = CURLE_READ_ERROR;
    CHECK(sdk.upload_team_file(path) == CRoute4Me::ERR_CURL_RESP);
    CHECK(transfers == before + 1 && matchesTeamUpload({}));
    transferResult = CURLE_OK;

    struct Failure { long http; const char* body; int code; };
    for (const auto& failure : {
            Failure{307, "{}", CRoute4Me::ERR_HTTP}, Failure{503, R"("unavailable")", CRoute4Me::ERR_HTTP},
            Failure{204, "", CRoute4Me::ERR_CURL_EMPTY}, Failure{200, "[]", CRoute4Me::ERR_JSON},
            Failure{200, "false", CRoute4Me::ERR_JSON}, Failure{200, "7", CRoute4Me::ERR_JSON},
            Failure{200, "null", CRoute4Me::ERR_JSON}, Failure{200, R"("id" trailing)", CRoute4Me::ERR_JSON},
            Failure{200, R"({"a":1,"a":2})", CRoute4Me::ERR_JSON},
            Failure{200, R"({"errors":["invalid"]})", CRoute4Me::ERR_API}}) {
        status = failure.http;
        response = failure.body;
        const auto previous = transfers;
        CHECK(sdk.upload_team_file(path) == failure.code && transfers == previous + 1);
        CHECK(sdk.get_raw_resp() == response && matchesTeamUpload({}));
    }
    CHECK(sdk.get_json_resp()["errors"][0] == "invalid");

    status = 503;
    response = R"({"legacy":true})";
    CHECK(sdk.upload_file(path.c_str()) == 0 && sdk.get_json_resp()["legacy"] == true);
    CHECK(captured.url == std::string(CRoute4Me::UPLOAD_SERVICE) + "?api_key=key%26value&format=json");
    CHECK(files == (Fields{{"strFilename", path}}) && texts.empty() && captured.headers.empty() && detached());
    status = 200;
    response = "{}";
    CHECK(sdk.upload_team_file(path) == 0 && matchesTeamUpload({}) && sdk.get_json_resp().empty());
    return true;
}
}

extern "C" curl_mime* __real_curl_mime_init(CURL*);
extern "C" curl_mime* __wrap_curl_mime_init(CURL* handle)
{
    files.clear();
    texts.clear();
    namedPart = nullptr;
    return __real_curl_mime_init(handle);
}

extern "C" CURLcode __real_curl_mime_name(curl_mimepart*, const char*);
extern "C" CURLcode __wrap_curl_mime_name(curl_mimepart* part, const char* name)
{
    namedPart = part;
    partName = name;
    return __real_curl_mime_name(part, name);
}

extern "C" CURLcode __wrap_curl_mime_filedata(curl_mimepart* part, const char* filePath)
{
    if (part != namedPart || !filePath) return CURLE_BAD_FUNCTION_ARGUMENT;
    if (partName == failPart) return CURLE_READ_ERROR;
    files.emplace_back(partName, filePath);
    return CURLE_OK; // Capture the path without opening a file.
}

extern "C" CURLcode __real_curl_mime_data(curl_mimepart*, const char*, size_t);
extern "C" CURLcode __wrap_curl_mime_data(curl_mimepart* part, const char* value, size_t size)
{
    if (part != namedPart || !value) return CURLE_BAD_FUNCTION_ARGUMENT;
    if (partName == failPart) return CURLE_OUT_OF_MEMORY;
    texts.emplace_back(partName, size == CURL_ZERO_TERMINATED ? std::string(value) : std::string(value, size));
    return __real_curl_mime_data(part, value, size);
}

extern "C" void __real_curl_mime_free(curl_mime*);
extern "C" void __wrap_curl_mime_free(curl_mime* form)
{
    if (form && form == simulated_curl::attachedMime) freedWhileAttached = true;
    __real_curl_mime_free(form);
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        UploadClient sdk("key&value", true);
        passed = requests(sdk) && failuresAndReuse(sdk);
    }
    CRoute4Me::cleanup();
    return passed ? 0 : 1;
}
