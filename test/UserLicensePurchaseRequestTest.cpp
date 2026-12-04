#include "SimulatedCurl.h"

#include <iostream>
#include <sstream>
#include <route4me.h>

namespace {
using namespace simulated_curl;

bool check(CRoute4Me& sdk)
{
    Json::Value purchase(Json::objectValue);
    purchase["member_id"] = Json::Int64(5000000000LL);
    purchase["session_guid"] = "fixture-session";
    purchase["device_id"] = "fixture-device";
    purchase["device_type"] = "fixture-type";
    purchase["subscription_name"] = "fixture-subscription";
    purchase["token"] = "fixture-token";
    purchase["payload"] = "opaque +/=&";
    purchase["format"] = "json";
    purchase["extension"] = Json::Value();
    const auto original = purchase;
    const auto before = transfers;
    if (sdk.purchase_user_license(purchase) != -1 || transfers != before) return false;
    for (const char* name : {"member_id", "session_guid", "device_id", "device_type",
                             "subscription_name", "token", "payload", "format"}) {
        auto missing = purchase;
        missing.removeMember(name);
        if (sdk.submit_user_license_purchase(missing) != CRoute4Me::ERR_PARAM || transfers != before)
            return false;
    }
    if (sdk.submit_user_license_purchase(Json::Value(Json::arrayValue)) != CRoute4Me::ERR_SYNTAX ||
        transfers != before) return false;

    response = R"({"accepted":false,"reason":"fixture response"})";
    if (sdk.submit_user_license_purchase(purchase) != 0 || transfers != before + 1 ||
        purchase != original || sdk.get_raw_resp() != response || !sdk.get_json_resp().isNull() ||
        captured.method != "POST" || captured.url != "https://api.route4me.com/api/member/user_license.php?api_key=t%26k" ||
        captured.headers != std::vector<std::string>{"Content-Type: application/json", "Accept: application/json"} ||
        usedMime || !detached()) return false;
    std::istringstream stream(captured.payload);
    Json::Value sent;
    Json::CharReaderBuilder reader;
    std::string errors;
    if (!Json::parseFromStream(reader, stream, &sent, &errors) || sent != original) {
        std::cerr << "Purchase JSON fields changed on the wire\n";
        return false;
    }

    status = 403;
    response = "fixture denial";
    if (sdk.submit_user_license_purchase(purchase) != CRoute4Me::ERR_HTTP ||
        transfers != before + 2 || sdk.get_raw_resp() != response || !detached()) return false;
    status = 200;
    transferResult = CURLE_RECV_ERROR;
    if (sdk.submit_user_license_purchase(purchase) != CRoute4Me::ERR_CURL_RESP ||
        transfers != before + 3 || !detached()) return false;
    transferResult = CURLE_OK;
    response = std::string("opaque\0reply", 12);
    return sdk.submit_user_license_purchase(purchase) == 0 && sdk.get_raw_resp() == response &&
        purchase == original && transfers == before + 4 && detached();
}
}

int main()
{
    CRoute4Me::init();
    bool passed;
    {
        CRoute4Me sdk("t&k");
        passed = check(sdk);
    }
    CRoute4Me::cleanup();
    if (!passed) std::cerr << "User license purchase request failed\n";
    return passed ? 0 : 1;
}
