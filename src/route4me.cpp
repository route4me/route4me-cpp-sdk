
/**
 *
 * Rout4me API C++ client
 *
 */

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <curl/curl.h>
#include <sstream>
#include <new>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#include "../include/route4me.h"

static bool make_arg(CURL* curl, const char* url, const Json::Value& props, std::string& ret,
                     bool include_empty_strings = false);

namespace {
const char* vehicles_v5 = "https://wh.route4me.com/modules/api/v5.0/vehicles";
const char* address_barcodes_host = "https://wh.route4me.com/modules/api/v5.0/address-barcodes";
const char* address_book_v5 = "https://wh.route4me.com/modules/api/v5.0/address-book/addresses";
const char* location_types_v5 = "https://wh.route4me.com/modules/api/v5.0/address-book/locations/types";
const char* facilities_v5 = "https://wh.route4me.com/modules/api/v5.0/facilities";
const char* address_book_group_v4 = "https://api.route4me.com/api.v4/address_book_group.php";

bool encode_url_component(CURL *curl, std::string_view input, std::string& output)
{
    if (input.empty()) {
        output.clear();
        return true;
    }
    if (input.size() > static_cast<size_t>(std::numeric_limits<int>::max()))
        return false;

    std::unique_ptr<char, decltype(&curl_free)> encoded(
        curl_easy_escape(curl, input.data(), static_cast<int>(input.size())), curl_free);
    if (!encoded)
        return false;
    output = encoded.get();
    return true;
}

bool encode_path_segment(CURL* curl, std::string_view value, std::string& encoded)
{
    if (!encode_url_component(curl, value, encoded))
        return false;
    if (encoded == ".")
        encoded = "%2E";
    else if (encoded == "..")
        encoded = "%2E%2E";
    return true;
}

bool append_query_name(CURL* curl, std::string_view name, std::string& url)
{
    // libcurl leaves RFC 3986 unreserved ASCII bytes unchanged.
    const auto unreserved = [](unsigned char c) {
        return (c >= u8'A' && c <= u8'Z') || (c >= u8'a' && c <= u8'z') ||
               (c >= u8'0' && c <= u8'9') || c == u8'-' || c == u8'.' || c == u8'_' || c == u8'~';
    };
    if (name.size() > static_cast<size_t>(std::numeric_limits<int>::max()))
        return false;
    if (std::all_of(name.begin(), name.end(), unreserved)) {
        url.append(name);
        return true;
    }
    std::string encoded;
    if (!encode_url_component(curl, name, encoded))
        return false;
    url += encoded;
    return true;
}

// Subclasses may still populate the protected formpost member. Keep that
// compatibility path isolated; the SDK's own multipart requests use MIME.
void free_legacy_form(curl_httppost *form)
{
    CURL_IGNORE_DEPRECATION(curl_formfree(form);)
}

CURLcode set_legacy_form(CURL *handle, curl_httppost *form)
{
    CURL_IGNORE_DEPRECATION(return curl_easy_setopt(handle, CURLOPT_HTTPPOST, form);)
}
} // namespace

///////////////////////////////////////////////////////////////////////////////
// Constants

const char *CRoute4Me::R4_API_HOST = "https://www.route4me.com/api.v4/optimization_problem.php";
const char *CRoute4Me::R4_SHOW_ROUTE_HOST = "https://www.route4me.com/route4me.php";
const char *CRoute4Me::R4_ROUTE_HOST = "https://www.route4me.com/api.v4/route.php";
const char *CRoute4Me::R4_SET_GPS_HOST = "https://www.route4me.com/track/set.php";
const char *CRoute4Me::R4_ADDRESS_HOST = "https://www.route4me.com/api.v4/address.php";
const char *CRoute4Me::R4_DUPLICATE_ROUTE_HOST = "https://www.route4me.com/actions/duplicate_route.php";
const char *CRoute4Me::R4_ADD_ROUTE_NOTES = "https://www.route4me.com/actions/addRouteNotes.php";
const char *CRoute4Me::R4_ADDRESS_BOOK = "https://www.route4me.com/api.v4/address_book.php";
const char *CRoute4Me::R5_ADDRESS_BOOK_GROUPS = "https://wh.route4me.com/modules/api/v5.0/address-book/groups";
const char *CRoute4Me::R4_AVOIDANCE_HOST = "https://www.route4me.com/api.v4/avoidance.php";
const char *CRoute4Me::R4_ORDER_HOST = "https://www.route4me.com/api.v4/order.php";
const char *CRoute4Me::R4_ORDER_CUSTOM_FIELDS_HOST = "https://api.route4me.com/api.v4/order_custom_user_fields.php";
const char *CRoute4Me::R4_ACTIVITIES = "https://www.route4me.com/api/get_activities.php";
const char *CRoute4Me::R4_ACTIVITY_FEED = "https://www.route4me.com/api.v4/activity_feed.php";
const char *CRoute4Me::SCHEDULE_CALENDAR_SERVICE = "https://api.route4me.com/api/schedule_calendar_data.php";
const char *CRoute4Me::R5_SCHEDULES_HOST = "https://wh.route4me.com/modules/api/v5.0/recurring-routes/schedules";
const char *CRoute4Me::R5_ROUTE_SCHEDULES_HOST = "https://wh.route4me.com/modules/api/v5.0/recurring-routes/route-schedules";
const char *CRoute4Me::R4_USERS = "https://www.route4me.com/api/member/view_users.php";
const char *CRoute4Me::R4_TERRITORY_HOST = "https://route4me.com/api.v4/territory.php";
const char *CRoute4Me::R5_TERRITORIES_HOST = "https://wh.route4me.com/modules/api/v5.0/territories";
const char *CRoute4Me::R5_AUTOMATIC_TERRITORIES_HOST = "https://wh.route4me.com/modules/api/v5.0/automatic-territories";
const char *CRoute4Me::AUTHENTICATION_SERVICE = "https://www.route4me.com/actions/authenticate.php";
const char *CRoute4Me::REGISTRATION_SERVICE = "https://www.route4me.com/actions/register_action.php";
const char *CRoute4Me::TRACKING_SERVICE = "https://route4me.com/api.v4/status.php";
const char *CRoute4Me::LOCATION_SERVICE = "https://www.route4me.com/api/track/get_device_location.php";
const char *CRoute4Me::MERGE_SERVICE = "https://www.route4me.com/actions/merge_routes.php";
const char *CRoute4Me::SHARE_SERVICE = "https://www.route4me.com/actions/route/share_route.php";
const char *CRoute4Me::ADDRESS_VISITED_SERVICE = "https://www.route4me.com/api/address/update_address_visited.php";
const char *CRoute4Me::GEOCODER = "https://www.route4me.com/api/geocoder.php";
const char *CRoute4Me::STREET_SERVICE = "https://rapid.route4me.com/street_data/";
const char *CRoute4Me::USER_LICENSE_SERVICE = "https://www.route4me.com/api/member/user_license.php";
const char *CRoute4Me::DEVICE_LICENSE_SERVICE = "https://www.route4me.com/api/device/verify_device_license.php";
const char *CRoute4Me::USER_SERVICE = "https://www.route4me.com/api.v4/user.php";
const char *CRoute4Me::VALIDATE_SESSION = "https://www.route4me.com/datafeed/session/validate_session.php";
const char *CRoute4Me::CONFIG_SERVICE = "https://route4me.com/api.v4/configuration-settings.php";
const char *CRoute4Me::VEHICLES_SERVICE = "https://www.route4me.com/api/vehicles/view_vehicles.php";
const char *CRoute4Me::TELEMATICS_VENDORS_HOST = "https://telematics.route4me.com/api/vendors.php";
const char *CRoute4Me::OA_VENDORS_HOST = "https://oa.route4me.com/api/v1/vendors";
const char *CRoute4Me::R5_VEHICLE_PROFILES_HOST = "https://wh.route4me.com/modules/api/v5.0/vehicle-profiles";
const char *CRoute4Me::R5_VEHICLE_CAPACITY_PROFILES_HOST = "https://wh.route4me.com/modules/api/v5.0/vehicle-capacity-profiles";
const char *CRoute4Me::PREVIEW_SERVICE = "https://www.route4me.com/actions/upload/csv-xls-preview.php";
const char *CRoute4Me::UPLOAD_SERVICE = "https://www.route4me.com/actions/upload/upload.php";
const char *CRoute4Me::UPLOAD_GEOCODING = "https://www.route4me.com/actions/upload/csv-xls-geocode.php";
const char *CRoute4Me::TELEMATICS_REGISTER_HOST = "https://api.route4me.com/api.v4/telematics/register.php";
const char *CRoute4Me::TELEMATICS_CONNECTIONS_HOST = "https://api.route4me.com/api.v4/telematics/connections.php";
const char *CRoute4Me::TELEMATICS_VENDORS_INFO_HOST = "https://api.route4me.com/api.v4/telematics/vendors.php";
const char *CRoute4Me::R5_TELEMATICS_SYNC_HOST = "https://wh.route4me.com/modules/api/v5.0/vehicles/sync/pending";
const char *CRoute4Me::TELEMATICS_GATEWAY_CONNECTIONS_HOST = "https://production-api-telematics.route4me.com/api/connections";

const char *CRoute4Me::Driving = "Driving";
const char *CRoute4Me::Walking = "Walking";
const char *CRoute4Me::Trucking = "Trucking";
const char *CRoute4Me::MI = "mi";
const char *CRoute4Me::KM = "km";

const char *CRoute4Me::Highways = "Highways";
const char *CRoute4Me::Tolls = "Tolls";
const char *CRoute4Me::MinimizeHighways = "minimizeHighways";
const char *CRoute4Me::MinimizeTolls = "minimizeTolls";
const char *CRoute4Me::None = "";

const char *CRoute4Me::Distance = "Distance";
const char *CRoute4Me::Time = "Time";
const char *CRoute4Me::TimeWithTraffic = "timeWithTraffic";

const char *CRoute4Me::Web = "web";
const char *CRoute4Me::IPhone = "iphone";
const char *CRoute4Me::IPad = "ipad";
const char *CRoute4Me::AndroidPhone = "android_phone";
const char *CRoute4Me::AndroidTablet = "android_tablet";

const char *CRoute4Me::Csv = "csv";
const char *CRoute4Me::Serialized = "serialized";
const char *CRoute4Me::Xml = "xml";

const char *CRoute4Me::PathNone = "None";
const char *CRoute4Me::Points = "Points";

CRoute4Me::key2tp CRoute4Me::get_route_q_req[] = {
    {"state", Json::uintValue},
    {"limit", Json::uintValue},
    {"offset", Json::uintValue},
    {"device_tracking_history", Json::uintValue},
    {"route_path_output", Json::stringValue},
    {"route_id", Json::stringValue},
    {"directions", Json::uintValue}
};

CRoute4Me::key2tp CRoute4Me::set_gps_req[] = {
    {"format", Json::stringValue},
    {"member_id", Json::intValue},
    {"route_id", Json::stringValue},
    {"course", Json::intValue},
    {"speed", Json::realValue},
    {"lat", Json::realValue},
    {"lng", Json::realValue},
    {"device_type", Json::stringValue},
    {"device_guid", Json::stringValue},
    {"device_timestamp", Json::stringValue}
};

CRoute4Me::key2tp CRoute4Me::get_route_address_req[] = {

    {"route_id", Json::stringValue},
    {"route_destination_id", Json::stringValue},
    {"notes", Json::booleanValue}

};

CRoute4Me::key2tp CRoute4Me::get_address_notes_req[] = {
    {"route_id", Json::stringValue},
    {"address_id", Json::stringValue}
};

CRoute4Me::key2tp CRoute4Me::get__multiple_routes_req[] = {
    {"state", Json::uintValue},
    {"limit", Json::uintValue},
    {"offset", Json::uintValue}
};

CRoute4Me::key2tp CRoute4Me::get_address_book_contact_req[] = {
    {"address_id", Json::stringValue},
    {"limit", Json::uintValue},
    {"offset", Json::uintValue},
    {"start", Json::uintValue},
    {"query", Json::stringValue},
    {"fields", Json::stringValue},
    {"display", Json::stringValue}
};

CRoute4Me::key2tp CRoute4Me::update_route_req[] = {
    {"route_id", Json::stringValue},
    {"route_destination_id", Json::stringValue}
  //  {"custom_fields", Json::arrayValue}
};

CRoute4Me::key2tp CRoute4Me::update_route_data_req[] = {
    {"route_id", Json::stringValue}
};

CRoute4Me::key2tp CRoute4Me::duplicate_route_req[] = {
    {"route_id", Json::stringValue},
    {"to", Json::stringValue}
};

CRoute4Me::key2tp CRoute4Me::delete_route_req[] = {
    {"route_id", Json::stringValue}
};

CRoute4Me::key2tp CRoute4Me::add_address_notes_req[] = {
      {"route_id", Json::stringValue},
      {"address_id", Json::stringValue},
      {"dev_lat", Json::realValue},
      {"dev_lng", Json::realValue},
      {"device_type", Json::stringValue}
};

CRoute4Me::key2tp CRoute4Me::add_address_req[] = {
    {"route_id", Json::stringValue},
    {"route_destination_id", Json::stringValue}
};
///////////////////////////////////////////////////////////////////////////////
// Construction

CRoute4Me::CRoute4Me(const char *key, bool verbose) :
    m_key(key), m_err_code(0), m_curl(0), formpost(NULL), m_verbose(verbose)
{
    m_curl = curl_easy_init();
}

CRoute4Me::~CRoute4Me()
{
    if(m_curl)
        curl_easy_cleanup(m_curl);
    if (formpost)
        free_legacy_form(formpost);
}

///////////////////////////////////////////////////////////////////////////////
// API calls

int CRoute4Me::get_route_q()
{
    Json::Value props(Json::objectValue);
    props["limit"] = 10;
    props["offset"] = 0;
    return get_route_q(props);
}

int CRoute4Me::get_route_q(Json::Value& props)
{
    props["api_key"] = m_key;
    if(!validate(props, CRoute4Me::get_route_q_req, sizeof(CRoute4Me::get_route_q_req)/sizeof(CRoute4Me::key2tp)))
        return m_err_code;
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_API_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::get_multiple_routes()
{
    static const char* m[] = {"limit", "offset", "api_key"};
    Json::Value props(Json::objectValue);
    props["limit"] = 10;
    props["offset"] = 0;
    props["api_key"] = m_key;
    if(!validate(props, CRoute4Me::get__multiple_routes_req, sizeof(CRoute4Me::get__multiple_routes_req)/sizeof(CRoute4Me::key2tp),
                 m, sizeof(m)/sizeof(*m)))
        return m_err_code;
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ROUTE_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::get_route_by_id(const char *route_id)
{
    Json::Value props(Json::objectValue);
    props["route_id"] = route_id;
    return get_route(props);
}

int CRoute4Me::get_route(Json::Value& props)
{
    static const char *m[] = {"route_id"};
    props["api_key"] = m_key;
    if(!validate(props, CRoute4Me::get_route_q_req, sizeof(CRoute4Me::get_route_q_req)/sizeof(CRoute4Me::key2tp),
                 m, sizeof(m)/sizeof(const char*)))
        return m_err_code;
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ROUTE_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::update_route(const char* route_id, const char* dest_id, const Json::Value& fields)
{
    static const char *m[] = {"api_key", "route_id", "route_destination_id"};
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["route_id"] = route_id;
    props["route_destination_id"] = dest_id;

    if(!validate(props, CRoute4Me::update_route_req,
                 sizeof(CRoute4Me::update_route_req)/sizeof(CRoute4Me::key2tp),
                 m, sizeof(m)/sizeof(const char*)))
        return m_err_code;
    Json::Value body(fields);
    request(CRoute4Me::REQ_PUT, CRoute4Me::R4_ROUTE_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::update_route(const char* route_id, const Json::Value& input_data)
{
    static const char *m[] = {"api_key", "route_id"};
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["route_id"] = route_id;

    if(!validate(props, CRoute4Me::update_route_data_req,
                 sizeof(CRoute4Me::update_route_data_req)/sizeof(CRoute4Me::key2tp),
                 m, sizeof(m)/sizeof(const char*)))
        return m_err_code;
    Json::Value body(input_data);
    request(CRoute4Me::REQ_PUT, CRoute4Me::R4_ROUTE_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::update_route(const char* route_id, const Json::Value& data, const Json::Value& options)
{
    if (!validate(options))
        return m_err_code;
    if (!route_id || !*route_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect nonempty route_id";
        return m_err_code;
    }
    if (!data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect route data as a JSON object";
        return m_err_code;
    }
    Json::Value query(options);
    query["api_key"] = m_key;
    query["route_id"] = route_id;
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isArray() || it->isObject()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect scalar route query param: " + it.name();
            return m_err_code;
        }
        if (it->isNumeric())
            *it = it->asString();
    }
    Json::Value body(data);
    request_json(REQ_PUT, R4_ROUTE_HOST, query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::move_addresses_from_route(const std::string& target_route_id, Json::Value route)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["route_id"] = target_route_id;
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    m_err_msg.clear();
    if (!validate(query)) return m_err_code;
    if (m_key.empty()) {
        m_err_msg = "an API key is required for moving route addresses";
        return m_err_code = ERR_PARAM;
    }
    if (!route.isObject()) {
        m_err_msg = "expected a route JSON object";
        return m_err_code = ERR_PARAM_TP;
    }

    std::string url;
    if (!make_arg(m_curl, "https://api.route4me.com/api.v4/route.php", query, url, true)) {
        m_err_msg = "cannot encode route query";
        return m_err_code = ERR_CURL;
    }
    Json::Value no_query(Json::objectValue);
    if (!perform_request(REQ_PUT, url.c_str(), no_query, route, nullptr, nullptr, true,
                         JsonResponseMode::strict_no_redirect, nullptr, "")) return m_err_code;
    if (!m_json_resp.isObject()) {
        m_err_msg = "expected an updated route JSON object";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::resequence_route(const char* route_id, const char* optimize, bool disable_optimization)
{
    if (!route_id || !*route_id || !optimize || !*optimize) {
        m_err_code = ERR_PARAM;
        m_err_msg = "route_id and optimize must be nonempty";
        return m_err_code;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["route_id"] = route_id;
    query["optimize"] = optimize;
    query["disable_optimization"] = disable_optimization ? 1 : 0;
    if (!validate(query))
        return m_err_code;
    Json::Value body;
    request_json(REQ_GET, "https://api.route4me.com/api.v3/route/reoptimize_2.php",
                 query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::duplicate_route(const char *route_id, const char* to)
{
    static const char *m[] = {"api_key", "route_id", "to"};
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["route_id"] = route_id;
    props["to"] = to;
    if(!validate(props, CRoute4Me::duplicate_route_req, sizeof(CRoute4Me::duplicate_route_req)/sizeof(CRoute4Me::key2tp),
                 m, sizeof(m)/sizeof(const char*)))
        return m_err_code;
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_DUPLICATE_ROUTE_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::delete_route(const char *route_id)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["route_id"] = route_id;
    if(!validate(props))
        return m_err_code;
    Json::Value null;
    request(CRoute4Me::REQ_DELETE, CRoute4Me::R4_ROUTE_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::get_route_path_points(const char *route_id, const char *route_path_output)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["route_id"] = route_id;
    props["route_path_output"] = route_path_output;
    if(!validate(props))
        return m_err_code;
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ROUTE_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::get_route_directions(const char *route_id, int directions)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["route_id"] = route_id;
    props["directions"] = directions;
    if(!validate(props))
        return m_err_code;
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ROUTE_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::get_route_query(const char *route_id, const char *query)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["route_id"] = route_id;
    props["query"] = query;
    if(!validate(props))
        return m_err_code;
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ROUTE_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::add_route_destinations(const char* route_id, Json::Value& body)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["route_id"] = route_id;

    if (!validate(props))
        return m_err_code;

    request(CRoute4Me::REQ_PUT, CRoute4Me::R4_ROUTE_HOST, props, body);

    return m_err_code;
}

int CRoute4Me::set_member_destination_flag(const char* endpoint, const char* route_id,
                                          const char* address_id, const char* field, bool value, int member_id)
{
    if (!route_id || !*route_id || !address_id || !*address_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "route_id and address_id must be nonempty";
        return m_err_code;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["route_id"] = route_id;
    query["address_id"] = address_id;
    query["member_id"] = member_id;
    query[field] = value ? 1 : 0;
    if (!validate(query))
        return m_err_code;
    Json::Value body;
    request(REQ_PUT, endpoint, query, body);
    return m_err_code;
}

int CRoute4Me::mark_address_visited(const char* route_id, const char* address_id, bool visited, int member_id)
{
    return set_member_destination_flag("https://api.route4me.com/api/address/update_address_visited.php",
                                       route_id, address_id, "is_visited", visited, member_id);
}

int CRoute4Me::mark_address_departed(const char* route_id, const char* address_id, bool departed, int member_id)
{
    return set_member_destination_flag("https://api.route4me.com/api/route/mark_address_departed.php",
                                       route_id, address_id, "is_departed", departed, member_id);
}

int CRoute4Me::set_detected_destination_flag(const char* route_id, const char* destination_id,
                                            const char* field, bool value)
{
    if (!route_id || !*route_id || !destination_id || !*destination_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "route_id and route_destination_id must be nonempty";
        return m_err_code;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["route_id"] = route_id;
    query["route_destination_id"] = destination_id;
    if (!validate(query))
        return m_err_code;
    Json::Value body(Json::objectValue);
    body[field] = value;
    request_json(REQ_PUT, "https://api.route4me.com/api.v4/address.php", query, body);
    return m_err_code;
}

int CRoute4Me::set_destination_status(ReqType method, const char* endpoint, const char* route_id,
                                      const char* address_id, const char* field, bool value,
                                      const Json::Value& member_id, JsonResponseMode mode)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!route_id || !*route_id || !address_id || !*address_id) {
        m_err_msg = "route_id and address_id must be nonempty";
        return m_err_code = ERR_PARAM;
    }
    query["api_key"] = m_key;
    query["route_id"] = route_id;
    query["address_id"] = address_id;
    query[field] = value ? 1 : 0;
    if (!member_id.isNull())
        query["member_id"] = member_id.asString();
    Json::Value body;
    if (!request_json(method, endpoint, query, body, mode))
        return m_err_code;
    if (mode == JsonResponseMode::destination_count) {
        if ((m_json_resp.type() != Json::intValue && m_json_resp.type() != Json::uintValue) ||
            (m_json_resp.type() == Json::intValue && m_json_resp.asInt64() < 0)) {
            m_err_msg = "expect a nonnegative integer destination count";
            return m_err_code = ERR_JSON;
        }
        return m_err_code;
    }
    return check_destination_status();
}

int CRoute4Me::check_destination_status()
{
    if (!m_json_resp.isObject() || !m_json_resp.isMember("status") || !m_json_resp["status"].isBool()) {
        m_err_msg = "expect boolean status in destination response";
        return m_err_code = ERR_JSON;
    }
    if (!m_json_resp["status"].asBool()) {
        m_err_msg = "destination status update failed";
        return m_err_code = ERR_API;
    }
    return m_err_code;
}

int CRoute4Me::mark_address_visited_action(const char* route_id, const char* address_id, bool visited,
                                          Json::Int64 member_id)
{
    return set_destination_status(REQ_PUT, "https://api.route4me.com/actions/address/update_address_visited.php",
                                  route_id, address_id, "is_visited", visited, Json::Value(member_id), JsonResponseMode::strict);
}

int CRoute4Me::mark_address_visited_put(const char* route_id, const char* address_id, Json::Int64 member_id)
{
    if (m_key.empty() || !route_id || !*route_id || !address_id || !*address_id || member_id < 0) {
        m_json_resp = Json::Value();
        m_raw_resp.clear();
        m_err_msg = "supply an API key, route ID, address ID and a nonnegative member ID";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue), body(Json::objectValue);
    query["route_id"] = route_id;
    query["address_id"] = address_id;
    query["api_key"] = m_key;
    query["format"] = "json";
    query["is_visited"] = 1;
    if (member_id > 0) query["member_id"] = std::to_string(member_id);
    m_err_msg.clear();
    if (!validate(query)) {
        m_json_resp = Json::Value();
        m_raw_resp.clear();
        return m_err_code;
    }
    if (!perform_request(REQ_PUT, "https://www.route4me.com/api/route/mark_address_visited.php", query, body,
                         nullptr, nullptr, true, JsonResponseMode::strict_200, nullptr, ""))
        return m_err_code;
    return check_destination_status();
}

int CRoute4Me::mark_address_departed_get(const char* route_id, const char* address_id, bool departed)
{
    return set_destination_status(REQ_GET, "https://api.route4me.com/api/route/mark_address_departed.php",
                                  route_id, address_id, "is_departed", departed, Json::Value(), JsonResponseMode::strict);
}

int CRoute4Me::mark_address_departed_get(const char* route_id, const char* address_id, bool departed,
                                        Json::Int64 member_id)
{
    return set_destination_status(REQ_GET, "https://api.route4me.com/api/route/mark_address_departed.php",
                                  route_id, address_id, "is_departed", departed, Json::Value(member_id), JsonResponseMode::strict);
}

int CRoute4Me::mark_address_visited_get(const char* route_id, const char* address_id, bool visited)
{
    return set_destination_status(REQ_GET, "https://api.route4me.com/actions/address/update_address_visited.php",
                                  route_id, address_id, "is_visited", visited, Json::Value(), JsonResponseMode::destination_count);
}

int CRoute4Me::mark_address_visited_get(const char* route_id, const char* address_id, bool visited,
                                       Json::Int64 member_id)
{
    return set_destination_status(REQ_GET, "https://api.route4me.com/actions/address/update_address_visited.php",
                                  route_id, address_id, "is_visited", visited, Json::Value(member_id), JsonResponseMode::destination_count);
}

int CRoute4Me::mark_address_detected_visited(const char* route_id, const char* destination_id, bool visited)
{
    return set_detected_destination_flag(route_id, destination_id, "is_visited", visited);
}

int CRoute4Me::mark_address_detected_departed(const char* route_id, const char* destination_id, bool departed)
{
    return set_detected_destination_flag(route_id, destination_id, "is_departed", departed);
}

int CRoute4Me::remove_address_from_route(const char* route_id, const char* route_destination_id)
{
    Json::Value props(Json::objectValue);

    props["api_key"] = m_key;
    props["route_id"] = route_id;
    props["route_destination_id"] = route_destination_id;

   if (!validate(props))
       return m_err_code;
    Json::Value null;
    request(CRoute4Me::REQ_DELETE, CRoute4Me::R4_ADDRESS_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::remove_route_destination(const char* route_id, const char* destination_id)
{
    if (m_key.empty() || !route_id || !*route_id || !destination_id || !*destination_id) {
        m_json_resp = Json::Value();
        m_raw_resp.clear();
        m_err_msg = "an API key, route ID and destination ID are required";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["format"] = "json";
    query["route_id"] = route_id;
    query["route_destination_id"] = destination_id;
    m_err_msg.clear();
    if (!validate(query)) return m_err_code;

    Json::Value body;
    if (!perform_request(REQ_DELETE, "https://api.route4me.com/api.v4/route.php", query, body,
                         nullptr, nullptr, true, JsonResponseMode::strict, nullptr, ""))
        return m_err_code;
    if (!m_json_resp.isObject() || !m_json_resp.isMember("deleted") || !m_json_resp["deleted"].isBool()) {
        m_err_msg = "expected a boolean deleted field in the route destination response";
        return m_err_code = ERR_JSON;
    }
    if (!m_json_resp["deleted"].asBool()) {
        m_err_msg = "route destination was not deleted";
        return m_err_code = ERR_API;
    }
    return m_err_code;
}

int CRoute4Me::move_route_destination(const char* to_route_id, const char* destination_id,
                                     const char* after_destination_id)
{
    if (!to_route_id || !*to_route_id || !destination_id || !*destination_id ||
        (after_destination_id && !*after_destination_id)) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect nonempty route and destination IDs";
        return m_err_code;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    const char* url = "https://api.route4me.com/actions/route/move_route_destination.php";
    if (after_destination_id)
        return post_form(url, query, {{"to_route_id", to_route_id}, {"route_destination_id", destination_id},
                         {"after_destination_id", after_destination_id}}, JsonResponseMode::strict);
    return post_form(url, query, {{"to_route_id", to_route_id}, {"route_destination_id", destination_id}},
                     JsonResponseMode::strict);
}

int CRoute4Me::delete_route_destinations(const Json::Value& destination_ids)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["format"] = "json";
    if (!validate(query))
        return m_err_code;
    if (!destination_ids.isArray()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect destination IDs as a JSON array";
        return m_err_code;
    }
    if (destination_ids.empty()) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect at least one destination ID";
        return m_err_code;
    }
    std::string joined;
    for (const auto& id : destination_ids) {
        if (!id.isString() && id.type() != Json::intValue && id.type() != Json::uintValue) {
            m_err_code = ERR_PARAM;
            m_err_msg = "expect positive integer or decimal string destination IDs";
            return m_err_code;
        }
        const std::string value = id.asString();
        if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos ||
            value.find_first_not_of('0') == std::string::npos) {
            m_err_code = ERR_PARAM;
            m_err_msg = "expect positive destination IDs without separators";
            return m_err_code;
        }
        if (!joined.empty()) joined += ',';
        joined += value;
    }
    return post_form("https://api.route4me.com/actions/route/delete_route_destination.php", query,
                     {{"route_destination_ids", joined.c_str()}}, JsonResponseMode::strict);
}

int CRoute4Me::merge_routes(const char *route_ids, const char *depot_address, MapPoint point, bool remove_origin)
{
    //TODO: Implement missing functionality
    return -1;
}

int CRoute4Me::share_routes(const char *route_id, const char *email, const char *format)
{
    Json::Value props(Json::objectValue);

    props["api_key"] = m_key;
    props["route_id"] = route_id;
    props["response_format"] = format;

    return post_form(SHARE_SERVICE, props, {{"recipient_email", email}});
}

int CRoute4Me::add_address_book_contacts(Json::Value& body)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;   
    if (!validate(props))
        return m_err_code;
    request(CRoute4Me::REQ_POST, CRoute4Me::R4_ADDRESS_BOOK, props, body);
    return m_err_code;
}

int CRoute4Me::create_address_book_contact_for_member_v4(const Json::Value& contact)
{
    const char* required[] = {"member_id"};
    if (!validate(contact, nullptr, 0, required, 1))
        return m_err_code;
    const auto& member_id = contact["member_id"];
    if (member_id.type() != Json::intValue && member_id.type() != Json::uintValue) {
        m_err_msg = "expect member_id as an integer";
        return m_err_code = ERR_PARAM_TP;
    }
    if (!member_id.isUInt64() || member_id.asUInt64() == 0) {
        m_err_msg = "expect a positive member_id";
        return m_err_code = ERR_PARAM;
    }

    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["member_id"] = member_id.asString();
    Json::Value body(contact);
    // Match the published curl -d request and keep the keyed URL out of verbose output.
    perform_request(REQ_POST, "https://api.route4me.com/api.v4/address_book.php", query, body,
                    nullptr, nullptr, false, JsonResponseMode::strict, nullptr, "");
    return m_err_code;
}

int CRoute4Me::get_address_book_contacts_by_text(const char* searchText)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["limit"] = 10;
    props["offset"] = 0;
    props["query"] = searchText;
    if(!validate(props))
        return m_err_code;
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ADDRESS_BOOK, props, null);
    return m_err_code;
}

int CRoute4Me::search_address_book_contacts(const Json::Value& filters)
{
    if (!validate(filters))
        return m_err_code;
    for (const char* field : {"query", "fields", "display"}) {
        if (filters.isMember(field) && !filters[field].isString()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = std::string("expect string param: ") + field;
            return m_err_code;
        }
    }
    for (const char* field : {"offset", "limit"}) {
        if (filters.isMember(field) &&
            !((filters[field].type() == Json::intValue && filters[field].asInt64() >= 0) ||
              filters[field].type() == Json::uintValue)) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = std::string("expect nonnegative integer param: ") + field;
            return m_err_code;
        }
    }
    Json::Value query(filters);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isObject() || it->isArray()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect scalar query param: " + it.name();
            return m_err_code;
        }
        if (it->isNumeric())
            *it = it->asString();
    }
    Json::Value body;
    request_json(REQ_GET, R4_ADDRESS_BOOK, query, body);
    return m_err_code;
}

int CRoute4Me::get_address_book_contacts(const char * address_id)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["address_id"] = address_id;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ADDRESS_BOOK, props, null);
    return m_err_code;
}

int CRoute4Me::get_address_book_contacts()
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["limit"] = 10;
    props["offset"] = 0;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ADDRESS_BOOK, props, null);
    return m_err_code;
}

int CRoute4Me::get_address_book_groups()
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props))
        return m_err_code;
    Json::Value body;
    request_json(REQ_GET, R5_ADDRESS_BOOK_GROUPS, props, body);
    return m_err_code;
}

int CRoute4Me::filter_address_book_groups_v5(const Json::Value& selection, const char* display)
{
    if (!validate(selection))
        return m_err_code;
    if (!selection["rules"].isObject()) {
        m_err_msg = "expect a group rules object";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (display)
        query["display"] = display;
    Json::Value body(selection);
    const std::string url = std::string(R5_ADDRESS_BOOK_GROUPS) + "/filter/all";
    request_json(REQ_POST, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::update_address_book_contacts(const char* address_id, Json::Value &body)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["address_id"] = address_id;
    if (!validate(props)) {
        return m_err_code;
    }
    request(CRoute4Me::REQ_PUT, CRoute4Me::R4_ADDRESS_BOOK, props, body);
    return m_err_code;
}

int CRoute4Me::remove_address_book_contacts(const char * address_id)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["address_id"] = address_id;
    if (!validate(props))
        return m_err_code;
    Json::Value null;
    request(CRoute4Me::REQ_DELETE, CRoute4Me::R4_ADDRESS_BOOK, props, null);
    return m_err_code;
}

int CRoute4Me::get_address_book_groups_v4(int offset, int limit)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (offset < 0 || limit <= 0) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect a nonnegative offset and a positive limit";
        return m_err_code;
    }
    query["api_key"] = m_key;
    query["offset"] = offset;
    query["limit"] = limit;
    Json::Value body;
    request_json(REQ_GET, address_book_group_v4, query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::request_address_book_group_item_v4(ReqType method, const char* group_id, const Json::Value& data)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (method != REQ_POST && (!group_id || !*group_id)) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect a nonempty address book group ID";
        return m_err_code;
    }
    if ((method == REQ_POST || method == REQ_PUT) && !data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect group fields as a JSON object";
        return m_err_code;
    }
    query["api_key"] = m_key;
    Json::Value body(data);
    if (method == REQ_GET)
        query["group_id"] = group_id;
    else if (method == REQ_PUT || method == REQ_DELETE)
        body["group_id"] = group_id;
    request_json(method, address_book_group_v4, query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_address_book_group_v4(const char* group_id)
{
    return request_address_book_group_item_v4(REQ_GET, group_id, Json::Value());
}

int CRoute4Me::create_address_book_group_v4(const Json::Value& data)
{
    return request_address_book_group_item_v4(REQ_POST, nullptr, data);
}

int CRoute4Me::update_address_book_group_v4(const char* group_id, const Json::Value& data)
{
    return request_address_book_group_item_v4(REQ_PUT, group_id, data);
}

int CRoute4Me::delete_address_book_group_v4(const char* group_id)
{
    return request_address_book_group_item_v4(REQ_DELETE, group_id, Json::Value());
}

int CRoute4Me::get_address_book_group_contacts_v4(const char* group_id, const Json::Value& fields)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!group_id || !*group_id) {
        m_err_msg = "expect a nonempty address book group ID";
        return m_err_code = ERR_PARAM;
    }
    if (!fields.isArray() || !std::all_of(fields.begin(), fields.end(),
                                         [](const Json::Value& field) { return field.isString(); })) {
        m_err_msg = "expect an array of field names";
        return m_err_code = ERR_PARAM_TP;
    }
    query["api_key"] = m_key;
    Json::Value body(Json::objectValue);
    body["group_id"] = group_id;
    body["fields"] = fields;
    request_json(REQ_POST, "https://api.route4me.com/api/address_book/get_search_group_addresses.php",
                 query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::search_address_book_groups_v4(const Json::Value& selection, const char* app_version)
{
    if (!validate(selection))
        return m_err_code;
    if (!selection["filter"].isObject()) {
        m_err_msg = "expect a group search filter object";
        return m_err_code = ERR_PARAM_TP;
    }
    for (auto it = selection.begin(); it != selection.end(); ++it) {
        const auto name = it.name();
        if (name != "fields" && name != "filter" && name != "offset" && name != "limit") {
            m_err_msg = "unexpected group search field: " + name;
            return m_err_code = ERR_PARAM;
        }
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (app_version)
        query["app_version"] = app_version;
    Json::Value body(selection);
    request_json(REQ_POST, "https://api.route4me.com/api.v4/address_book.php", query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::remove_address_book_contacts_by_ids(const Json::Value& address_ids)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    if (!address_ids.isArray()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect an array of address identifiers";
        return m_err_code;
    }
    if (address_ids.empty()) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect at least one address identifier";
        return m_err_code;
    }
    for (const auto& id : address_ids) {
        if (!(id.type() == Json::intValue || id.type() == Json::uintValue ||
              (id.isString() && !id.asString().empty()))) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect integer or nonempty string address identifiers";
            return m_err_code;
        }
    }
    Json::Value body(Json::objectValue);
    body["address_ids"] = address_ids;
    request_json(REQ_DELETE, R4_ADDRESS_BOOK, query, body);
    return m_err_code;
}

int CRoute4Me::get_address_book_contact_v5(const char* address_id)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!address_id || !*address_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect a nonempty address identifier";
        return m_err_code;
    }
    query["api_key"] = m_key;
    query["address_id"] = address_id;
    Json::Value body;
    const std::string url = std::string(address_book_v5) + "/show";
    request_json(REQ_GET, url.c_str(), query, body);
    return m_err_code;
}

int CRoute4Me::search_address_book_contacts_v5(const Json::Value& filters)
{
    if (!validate(filters))
        return m_err_code;
    for (const char* field : {"offset", "limit"}) {
        if (!filters.isMember(field)) {
            m_err_code = ERR_PARAM;
            m_err_msg = std::string("expect explicit page param: ") + field;
            return m_err_code;
        }
        const auto& value = filters[field];
        if (!((value.type() == Json::intValue && value.asInt64() >= 0) ||
              value.type() == Json::uintValue) || (std::strcmp(field, "limit") == 0 && value.asUInt64() == 0)) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = std::string("expect nonnegative integer offset and positive integer limit: ") + field;
            return m_err_code;
        }
    }
    return get_address_book_query_v5("/index/all", filters);
}

int CRoute4Me::request_location_type_v5(ReqType method, const char* location_type_id,
                                        const Json::Value& data, bool collection)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if ((method == REQ_POST || method == REQ_PUT) && !data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect location type data as a JSON object";
        return m_err_code;
    }
    std::string url(location_types_v5);
    if (!collection) {
        if (!location_type_id || !*location_type_id) {
            m_err_code = ERR_PARAM;
            m_err_msg = "expect nonempty location type ID";
            return m_err_code;
        }
        std::string encoded;
        if (!encode_path_segment(m_curl, location_type_id, encoded)) {
            m_err_code = ERR_CURL;
            m_err_msg = "cannot encode location type ID";
            return m_err_code;
        }
        url += "/" + encoded;
    }
    query["api_key"] = m_key;
    Json::Value body(data);
    request_json(method, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_location_types_v5()
{
    return request_location_type_v5(REQ_GET, nullptr, Json::Value(), true);
}

int CRoute4Me::get_location_type_v5(const char* location_type_id)
{
    return request_location_type_v5(REQ_GET, location_type_id, Json::Value());
}

int CRoute4Me::create_location_type_v5(const Json::Value& data)
{
    return request_location_type_v5(REQ_POST, nullptr, data, true);
}

int CRoute4Me::update_location_type_v5(const char* location_type_id, const Json::Value& data)
{
    return request_location_type_v5(REQ_PUT, location_type_id, data);
}

int CRoute4Me::delete_location_type_v5(const char* location_type_id)
{
    if (request_location_type_v5(REQ_DELETE, location_type_id, Json::Value()) != 0)
        return m_err_code;
    if (!m_json_resp.isObject() || !m_json_resp.isMember("status") || !m_json_resp["status"].isBool()) {
        m_err_msg = "expect boolean status in location type deletion response";
        return m_err_code = ERR_JSON;
    }
    if (!m_json_resp["status"].asBool()) {
        m_err_msg = "location type deletion failed";
        return m_err_code = ERR_API;
    }
    return m_err_code;
}

int CRoute4Me::get_facilities_v5()
{
    return get_facilities_v5(Json::Value(Json::objectValue));
}

int CRoute4Me::get_facilities_v5(const Json::Value& options)
{
    if (!validate(options))
        return m_err_code;
    Json::Value query(options);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        const auto name = it.name();
        const bool integer = name == "page" || name == "per_page" || name == "status" || name == "facility_type_id";
        const bool string = name == "search_query" || name == "filters";
        if (it->isNull() || it->isObject() || it->isArray() ||
            (integer && it->type() != Json::intValue && it->type() != Json::uintValue) ||
            (string && !it->isString())) {
            m_err_msg = "expect typed facility filters and non-null scalar query values";
            return m_err_code = ERR_PARAM_TP;
        }
        if (it->isNumeric())
            *it = it->asString();
    }
    Json::Value body;
    request_json(REQ_GET, facilities_v5, query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::request_facility_v5(ReqType method, const char* facility_id,
                                  const Json::Value& data, bool collection)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if ((method == REQ_POST || method == REQ_PUT) && !data.isObject()) {
        m_err_msg = "expect facility data as a JSON object";
        return m_err_code = ERR_PARAM_TP;
    }
    std::string url(facilities_v5);
    if (!collection) {
        if (!facility_id || !*facility_id) {
            m_err_msg = "expect nonempty facility ID";
            return m_err_code = ERR_PARAM;
        }
        std::string encoded;
        if (!encode_path_segment(m_curl, facility_id, encoded)) {
            m_err_msg = "cannot encode facility ID";
            return m_err_code = ERR_CURL;
        }
        url += "/" + encoded;
    }
    query["api_key"] = m_key;
    Json::Value body(data);
    request_json(method, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_facility_v5(const char* facility_id)
{
    return request_facility_v5(REQ_GET, facility_id, Json::Value());
}

int CRoute4Me::create_facility_v5(const Json::Value& data)
{
    return request_facility_v5(REQ_POST, nullptr, data, true);
}

int CRoute4Me::update_facility_v5(const char* facility_id, const Json::Value& data)
{
    return request_facility_v5(REQ_PUT, facility_id, data);
}

int CRoute4Me::delete_facility_v5(const char* facility_id)
{
    return request_facility_v5(REQ_DELETE, facility_id, Json::Value());
}

int CRoute4Me::get_facility_types_v5()
{
    return request_facility_v5(REQ_GET, "types", Json::Value());
}

int CRoute4Me::get_facility_type_v5(Json::Int64 facility_type_id)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (facility_type_id <= 0) {
        m_err_msg = "expect a positive facility type ID";
        return m_err_code = ERR_PARAM;
    }
    query["api_key"] = m_key;
    const std::string url = std::string(facilities_v5) + "/types/" + Json::Value(facility_type_id).asString();
    Json::Value body;
    request_json(REQ_GET, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::request_location_read_v5(const char* suffix, const Json::Value& options,
                                       bool array_response)
{
    Json::Value body(options);
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (!validate(body)) return m_err_code;
    if (m_key.empty()) return m_err_code = ERR_SYNTAX;
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    const std::string url = std::string("https://wh.route4me.com/modules/api/v5.0/address-book/locations/") + suffix;
    if (!request_json(REQ_POST, url.c_str(), query, body, JsonResponseMode::strict)) return m_err_code;
    if (array_response ? !m_json_resp.isArray() : !m_json_resp.isObject()) return m_err_code = ERR_API;
    return m_err_code;
}

int CRoute4Me::get_locations_combined_v5(const Json::Value& options)
{
    return request_location_read_v5("list/combined", options);
}

int CRoute4Me::get_locations_clustering_v5(const Json::Value& options)
{
    return request_location_read_v5("clustering", options);
}

int CRoute4Me::get_locations_heatmap_v5(const Json::Value& options)
{
    return request_location_read_v5("heatmap", options);
}

int CRoute4Me::get_locations_territories_v5(const Json::Value& options)
{
    return request_location_read_v5("territories", options);
}

int CRoute4Me::get_locations_export_columns_v5(const Json::Value& options)
{
    return request_location_read_v5("export/columns", options, true);
}

int CRoute4Me::export_locations_v5(const Json::Value& options)
{
    Json::Value body(options);
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    m_err_msg.clear();
    if (!validate(body)) return m_err_code;
    if (m_key.empty()) {
        m_err_msg = "an API key is required for a location export";
        return m_err_code = ERR_SYNTAX;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    perform_request(REQ_POST, "https://wh.route4me.com/modules/api/v5.0/address-book/locations/export",
                    query, body, nullptr, nullptr, true, JsonResponseMode::job, nullptr, "");
    return m_err_code;
}

int CRoute4Me::get_locations_list_v5(const Json::Value& options)
{
    if (!validate(options))
        return m_err_code;
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    Json::Value body(options);
    request_json(REQ_POST, "https://wh.route4me.com/modules/api/v5.0/address-book/locations/list",
                 query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_customers_list_v5(const Json::Value& options)
{
    if (!validate(options))
        return m_err_code;
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    Json::Value body(options);
    request_json(REQ_POST, "https://wh.route4me.com/modules/api/v5.0/customers/list",
                 query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::create_customer_v5(const Json::Value& data)
{
    return request_customer_v5(REQ_POST, nullptr, data);
}

int CRoute4Me::get_customer_v5(const char* customer_id)
{
    return request_customer_v5(REQ_GET, customer_id, Json::Value());
}

int CRoute4Me::update_customer_v5(const char* customer_id, const Json::Value& data)
{
    return request_customer_v5(REQ_PUT, customer_id, data);
}

int CRoute4Me::delete_customer_v5(const char* customer_id)
{
    return request_customer_v5(REQ_DELETE, customer_id, Json::Value());
}

int CRoute4Me::request_customer_v5(ReqType method, const char* customer_id, const Json::Value& data)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (m_key.empty()) {
        m_err_msg = "an API key is required for customers";
        return m_err_code = ERR_PARAM;
    }
    if ((method == REQ_POST || method == REQ_PUT) && !data.isObject()) {
        m_err_msg = "expect customer data as a JSON object";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    std::string url("https://wh.route4me.com/modules/api/v5.0/customers");
    if (method != REQ_POST) {
        if (!customer_id || !*customer_id) {
            m_err_msg = "a customer ID is required";
            return m_err_code = ERR_PARAM;
        }
        std::string encoded;
        if (!encode_path_segment(m_curl, customer_id, encoded)) {
            m_err_msg = "cannot encode customer ID";
            return m_err_code = ERR_CURL;
        }
        url += "/" + encoded;
    }
    Json::Value body(data);
    const auto mode = method == REQ_DELETE ? JsonResponseMode::empty_204 : JsonResponseMode::strict;
    if (!request_json(method, url.c_str(), query, body, mode)) return m_err_code;
    if (method != REQ_DELETE && !m_json_resp.isObject()) {
        m_err_msg = "expect a customer response object";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::create_driver_review_v5(const Json::Value& data)
{
    return request_driver_review_v5(DriverReviewOperation::create, nullptr, data);
}

int CRoute4Me::get_driver_review_v5(const char* review_id)
{
    return request_driver_review_v5(DriverReviewOperation::read, review_id, Json::Value());
}

int CRoute4Me::update_driver_review_v5(const char* review_id, const Json::Value& data)
{
    return request_driver_review_v5(DriverReviewOperation::update, review_id, data);
}

int CRoute4Me::update_driver_review_put_v5(const char* review_id, const Json::Value& data)
{
    return request_driver_review_v5(DriverReviewOperation::replace, review_id, data);
}

int CRoute4Me::get_driver_reviews_v5(const Json::Value& options)
{
    return request_driver_review_v5(DriverReviewOperation::list, nullptr, Json::Value(), options);
}

int CRoute4Me::get_driver_review_settings_v5(const char* tracking_number)
{
    return request_driver_review_v5(DriverReviewOperation::settings, tracking_number, Json::Value());
}

int CRoute4Me::get_driver_review_settings_by_member_v5()
{
    return request_driver_review_v5(DriverReviewOperation::member_settings, nullptr, Json::Value());
}

int CRoute4Me::upload_driver_review_settings_v5(const Json::Value& data)
{
    return request_driver_review_v5(DriverReviewOperation::upload_settings, nullptr, data);
}

int CRoute4Me::request_driver_review_v5(DriverReviewOperation operation, const char* id,
                                       const Json::Value& data, const Json::Value& options)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    const bool item = operation == DriverReviewOperation::read || operation == DriverReviewOperation::update ||
                      operation == DriverReviewOperation::replace;
    const bool writing = operation == DriverReviewOperation::create || operation == DriverReviewOperation::update ||
                         operation == DriverReviewOperation::replace || operation == DriverReviewOperation::upload_settings;
    if (m_key.empty() || ((item || operation == DriverReviewOperation::settings) && (!id || !*id))) {
        m_err_msg = "an API key and any required review ID or tracking number must be nonempty";
        return m_err_code = ERR_PARAM;
    }
    if ((writing && !data.isObject()) || !options.isObject()) {
        m_err_msg = "expect driver review data and options as JSON objects";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value query(options);
    query["api_key"] = m_key;
    if (operation == DriverReviewOperation::settings) query["tracking_number"] = id;
    for (auto it = query.begin(); it != query.end(); ++it) {
        const auto name = it.name();
        bool valid = !it->isNull() && !it->isObject() && !it->isArray();
        if (name == "rating" || name == "member_ids") {
            valid = it->isArray() || (name == "rating" &&
                    (it->type() == Json::intValue || it->type() == Json::uintValue));
            if (it->isArray()) for (const auto& value : *it)
                valid = valid && (value.type() == Json::intValue || value.type() == Json::uintValue);
        } else if (name == "member_id") {
            valid = it->type() == Json::intValue || it->type() == Json::uintValue;
        } else if (name == "page" || name == "per_page") {
            const Json::UInt64 minimum = name == "page" ? 0 : 1;
            valid = it->type() == Json::uintValue ? it->asUInt64() >= minimum :
                    it->type() == Json::intValue && it->asInt64() >= static_cast<Json::Int64>(minimum);
        } else if (name == "comments" || name == "start" || name == "end" || name == "text" || name == "tracking_number") {
            valid = it->isString();
        }
        if (!valid) {
            m_err_msg = "invalid driver review query option type";
            return m_err_code = ERR_PARAM_TP;
        }
    }
    if (!validate(query)) return m_err_code;
    std::string url("https://wh.route4me.com/modules/api/v5.0/driver-reviews");
    if (item) {
        std::string encoded;
        if (!encode_path_segment(m_curl, id, encoded)) {
            m_err_msg = "cannot encode driver review ID";
            return m_err_code = ERR_CURL;
        }
        url += "/" + encoded;
    } else if (operation == DriverReviewOperation::settings) url += "/settings/get";
    else if (operation == DriverReviewOperation::member_settings) url += "/settings/get-by-member";
    else if (operation == DriverReviewOperation::upload_settings) url += "/settings/upload";

    // The published form/explode array filters require repeated query names.
    bool first = true;
    const auto append = [&](const std::string& name, const Json::Value& value) {
        std::string encoded;
        const auto text = value.isBool() ? (value.asBool() ? std::string("1") : std::string("0")) : value.asString();
        if (!encode_url_component(m_curl, text, encoded)) return false;
        url += first ? '?' : '&';
        if (!append_query_name(m_curl, name, url)) return false;
        url += '=';
        url += encoded;
        first = false;
        return true;
    };
    for (auto it = query.begin(); it != query.end(); ++it) {
        bool encoded = true;
        if (it->isArray()) {
            for (const auto& value : *it) {
                if (!append(it.name(), value)) { encoded = false; break; }
            }
        } else encoded = append(it.name(), *it);
        if (!encoded) {
            m_err_msg = "cannot encode driver review query";
            return m_err_code = ERR_CURL;
        }
    }
    ReqType method = REQ_GET;
    if (operation == DriverReviewOperation::create || operation == DriverReviewOperation::upload_settings) method = REQ_POST;
    else if (operation == DriverReviewOperation::update) method = REQ_PATCH;
    else if (operation == DriverReviewOperation::replace) method = REQ_PUT;
    Json::Value body(data), noQuery;
    if (!request_json(method, url.c_str(), noQuery, body, JsonResponseMode::strict)) return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (!reply.isObject() || (reply.isMember("status") && !reply["status"].isBool())) {
        m_err_msg = "expect a driver review response object and boolean status when present";
        return m_err_code = ERR_JSON;
    }
    if (reply.isMember("status") && !reply["status"].asBool()) {
        m_err_msg = "driver review request failed";
        return m_err_code = ERR_API;
    }
    if ((operation == DriverReviewOperation::list && !reply["data"].isArray()) ||
        (operation == DriverReviewOperation::settings && !reply["data"].isObject())) {
        m_err_msg = "unexpected driver review response data type";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_address_book_query_v5(const char* path, const Json::Value& filters)
{
    for (const char* field : {"query", "fields", "display"}) {
        if (filters.isMember(field) && !filters[field].isString()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = std::string("expect string param: ") + field;
            return m_err_code;
        }
    }
    Json::Value query(filters);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isObject() || it->isArray()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect scalar query param: " + it.name();
            return m_err_code;
        }
        if (it->isNumeric())
            *it = it->asString();
    }
    const std::string url = std::string(address_book_v5) + path;
    Json::Value body;
    request_json(REQ_GET, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::post_address_book_query_v5(const char* path, const Json::Value& options)
{
    if (!validate(options))
        return m_err_code;
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    Json::Value body(options);
    const std::string url = std::string(address_book_v5) + path;
    request_json(REQ_POST, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::search_address_book_contacts_by_payload_v5(const Json::Value& options)
{
    return post_address_book_query_v5("/index/all", options);
}

int CRoute4Me::get_address_book_page_v5(const Json::Value& options)
{
    if (!validate(options))
        return m_err_code;
    for (const char* name : {"page", "per_page"}) {
        if (!options.isMember(name))
            continue;
        const auto& value = options[name];
        if (!((value.type() == Json::intValue && value.asInt64() > 0) ||
              (value.type() == Json::uintValue && value.asUInt64() > 0))) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = std::string("expect a positive integer for ") + name;
            return m_err_code;
        }
    }
    return get_address_book_query_v5("/index/pagination", options);
}

int CRoute4Me::get_address_book_page_by_payload_v5(const Json::Value& options)
{
    return post_address_book_query_v5("/index/pagination", options);
}

int CRoute4Me::get_address_book_clusters_v5(const Json::Value& options)
{
    if (!validate(options))
        return m_err_code;
    return get_address_book_query_v5("/index/clustering", options);
}

int CRoute4Me::get_address_book_clusters_by_payload_v5(const Json::Value& options)
{
    return post_address_book_query_v5("/index/clustering", options);
}

int CRoute4Me::get_address_book_custom_fields_v5()
{
    Json::Value options(Json::objectValue);
    if (!validate(options))
        return m_err_code;
    return get_address_book_query_v5("/custom-fields", options);
}

int CRoute4Me::update_address_book_contact_v5(const char* address_id, const Json::Value& data)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!address_id || !*address_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect a nonempty address identifier";
        return m_err_code;
    }
    if (!data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect address data as a JSON object";
        return m_err_code;
    }
    std::string encoded;
    if (!encode_path_segment(m_curl, address_id, encoded)) {
        m_err_code = ERR_CURL;
        m_err_msg = "cannot encode address identifier";
        return m_err_code;
    }
    const std::string url = std::string(address_book_v5) + "/" + encoded;
    query["api_key"] = m_key;
    Json::Value body(data);
    request_json(REQ_PUT, url.c_str(), query, body);
    return m_err_code;
}

int CRoute4Me::get_depot_service_docs()
{
    return request_depot_service("docs/", nullptr, false, DepotReply::object);
}

int CRoute4Me::get_depot_service_channel()
{
    return request_depot_service("api/v0.1/channel/", nullptr, false, DepotReply::object);
}

int CRoute4Me::list_depot_simulation_jobs()
{
    return request_depot_service("api/v0.1/jobs/", nullptr, true, DepotReply::array);
}

int CRoute4Me::get_depot_simulation_job(const std::string& job_id, const std::string& page)
{
    return request_depot_service("api/v0.1/jobs/", &job_id, true, DepotReply::array, page);
}

int CRoute4Me::view_depot_simulation_job(const std::string& job_id, const std::string& page)
{
    return request_depot_service("api/v0.1/job/view/", &job_id, false, DepotReply::array, page);
}

int CRoute4Me::download_depot_simulation_job(const std::string& job_id)
{
    return request_depot_service("api/v0.1/job/download/", &job_id, false, DepotReply::file);
}

int CRoute4Me::get_depot_simulation_routes(const std::string& depot_id)
{
    return request_depot_service("api/v0.1/routes/", &depot_id, true, DepotReply::object);
}

int CRoute4Me::delete_depot_simulation_job(const std::string& job_id)
{
    return request_depot_service("api/v0.1/jobs/", &job_id, true, DepotReply::deleted);
}

int CRoute4Me::request_depot_service(const char* path, const std::string* id, bool use_key,
                                    DepotReply shape, const std::string& page)
{
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    Json::Value query(Json::objectValue), body;
    if (!validate(query)) return m_err_code;
    if ((use_key && m_key.empty()) || (id && id->empty())) {
        m_err_msg = "missing depot service key or resource ID";
        return m_err_code = ERR_PARAM;
    }
    if (use_key) query["api_key"] = m_key;
    if (!page.empty()) query["page"] = page;
    std::string url = std::string("https://apps.route4me.com/depots/") + path;
    if (id) {
        std::string encoded;
        if (!encode_path_segment(m_curl, *id, encoded)) {
            m_err_msg = "cannot encode depot resource ID";
            return m_err_code = ERR_CURL;
        }
        url += encoded;
    }
    if (shape == DepotReply::file) {
        perform_request(REQ_GET, url.c_str(), query, body, nullptr, nullptr, false, JsonResponseMode::raw);
    } else if (shape == DepotReply::deleted) {
        perform_request(REQ_DELETE, url.c_str(), query, body, nullptr, nullptr, false, JsonResponseMode::empty_204);
    } else if (request_json(REQ_GET, url.c_str(), query, body, JsonResponseMode::strict)) {
        if (shape == DepotReply::array ? !m_json_resp.isArray() : !m_json_resp.isObject()) {
            m_err_msg = "unexpected depot service response";
            return m_err_code = ERR_JSON;
        }
    }
    return m_err_code;
}

int CRoute4Me::get_address_book_depots_v5()
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    Json::Value body;
    const std::string url = std::string(address_book_v5) + "/depots";
    request_json(REQ_GET, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_address_book_job_v5(const char* job_id, JsonResponseMode mode)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    if (!job_id || !*job_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect a nonempty address book job ID";
        return m_err_code;
    }
    std::string encoded;
    if (!encode_path_segment(m_curl, job_id, encoded)) {
        m_err_code = ERR_CURL;
        m_err_msg = "cannot encode address book job ID";
        return m_err_code;
    }
    const char* tracker = mode == JsonResponseMode::job_status ? "/job-tracker/status/" : "/job-tracker/result/";
    const std::string url = std::string(address_book_v5) + tracker + encoded;
    Json::Value body;
    request_json(REQ_GET, url.c_str(), query, body, mode);
    return m_err_code;
}

int CRoute4Me::get_address_book_job_status_v5(const char* job_id)
{
    return get_address_book_job_v5(job_id, JsonResponseMode::job_status);
}

int CRoute4Me::get_address_book_job_result_v5(const char* job_id)
{
    return get_address_book_job_v5(job_id, JsonResponseMode::job);
}

int CRoute4Me::create_address_book_contact_v5(const Json::Value& contact)
{
    if (!validate(contact))
        return m_err_code;
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    Json::Value body(contact);
    request_json(REQ_POST, address_book_v5, query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::create_address_book_contacts_v5(const Json::Value& contacts)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!contacts.isArray()) {
        m_err_msg = "expect an array of contact objects";
        return m_err_code = ERR_PARAM_TP;
    }
    if (contacts.empty()) {
        m_err_msg = "expect at least one contact";
        return m_err_code = ERR_PARAM;
    }
    for (const auto& contact : contacts) {
        if (!contact.isObject()) {
            m_err_msg = "expect a JSON object for each contact";
            return m_err_code = ERR_PARAM_TP;
        }
    }
    query["api_key"] = m_key;
    Json::Value body(Json::objectValue);
    body["data"] = contacts;
    const std::string url = std::string(address_book_v5) + "/batch-create";
    request_json(REQ_POST, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

bool CRoute4Me::validate_address_book_ids_v5(const Json::Value& address_ids)
{
    if (!address_ids.isArray()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect an array of integer address identifiers";
        return false;
    }
    if (address_ids.empty()) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect at least one address identifier";
        return false;
    }
    for (const auto& id : address_ids) {
        if (id.type() != Json::intValue && id.type() != Json::uintValue) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect integer address identifiers";
            return false;
        }
    }
    return true;
}

int CRoute4Me::update_address_book_contacts_by_ids_v5(const Json::Value& address_ids, const Json::Value& changes)
{
    Json::Value query(Json::objectValue);
    if (!validate(query) || !validate_address_book_ids_v5(address_ids))
        return m_err_code;
    if (!changes.isObject()) {
        m_err_msg = "expect contact changes as a JSON object";
        return m_err_code = ERR_PARAM_TP;
    }
    query["api_key"] = m_key;
    Json::Value body(changes);
    body["address_ids"] = address_ids;
    const std::string url = std::string(address_book_v5) + "/batch-update";
    request_json(REQ_PUT, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::update_address_book_contacts_by_areas_v5(const Json::Value& filter, const Json::Value& changes)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!filter.isObject() || !changes.isObject()) {
        m_err_msg = "expect an area filter and contact changes as JSON objects";
        return m_err_code = ERR_PARAM_TP;
    }
    if (filter.empty()) {
        m_err_msg = "expect a nonempty area filter";
        return m_err_code = ERR_PARAM;
    }
    query["api_key"] = m_key;
    Json::Value body(Json::objectValue);
    body["filter"] = filter;
    body["data"] = changes;
    const std::string url = std::string(address_book_v5) + "/update-by-areas";
    request_json(REQ_PUT, url.c_str(), query, body, JsonResponseMode::job);
    return m_err_code;
}

int CRoute4Me::request_address_book_ids_v5(ReqType method, const char* operation,
                                          const Json::Value& address_ids)
{
    Json::Value query(Json::objectValue);
    if (!validate(query) || !validate_address_book_ids_v5(address_ids))
        return m_err_code;
    query["api_key"] = m_key;
    Json::Value body(Json::objectValue);
    body["address_ids"] = address_ids;
    const std::string url = std::string(address_book_v5) + "/" + operation;
    request_json(method, url.c_str(), query, body,
                 method == REQ_DELETE ? JsonResponseMode::job : JsonResponseMode::normal);
    return m_err_code;
}

int CRoute4Me::get_address_book_contacts_by_ids_v5(const Json::Value& address_ids)
{
    return request_address_book_ids_v5(REQ_POST, "show", address_ids);
}

int CRoute4Me::remove_address_book_contacts_by_ids_v5(const Json::Value& address_ids)
{
    return request_address_book_ids_v5(REQ_DELETE, "delete", address_ids);
}

int CRoute4Me::remove_address_book_contacts_by_areas_v5(const Json::Value& filter)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!filter.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect an area filter as a JSON object";
        return m_err_code;
    }
    query["api_key"] = m_key;
    Json::Value body(Json::objectValue);
    body["filter"] = filter;
    const std::string url = std::string(address_book_v5) + "/delete-by-areas";
    request_json(REQ_DELETE, url.c_str(), query, body, JsonResponseMode::job);
    return m_err_code;
}

int CRoute4Me::submit_address_book_export_v5(const char* operation, const Json::Value& data)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    Json::Value body(data);
    const std::string url = std::string(address_book_v5) + "/" + operation;
    request_json(REQ_POST, url.c_str(), query, body, JsonResponseMode::job);
    return m_err_code;
}

int CRoute4Me::export_address_book_contacts_by_ids_v5(const Json::Value& address_ids, const char* filename)
{
    if (!validate_address_book_ids_v5(address_ids))
        return m_err_code;
    if (!filename || !*filename) {
        m_err_msg = "expect a nonempty export filename";
        return m_err_code = ERR_PARAM;
    }
    Json::Value body(Json::objectValue);
    body["ids"] = address_ids;
    body["filename"] = filename;
    return submit_address_book_export_v5("export", body);
}

int CRoute4Me::export_address_book_contacts_by_area_ids_v5(const Json::Value& territory_ids, const char* filename)
{
    if (!territory_ids.isArray()) {
        m_err_msg = "expect an array of string territory identifiers";
        return m_err_code = ERR_PARAM_TP;
    }
    if (territory_ids.empty() || !filename || !*filename) {
        m_err_msg = "expect territory identifiers and a nonempty export filename";
        return m_err_code = ERR_PARAM;
    }
    for (const auto& id : territory_ids) {
        if (!id.isString()) {
            m_err_msg = "expect string territory identifiers";
            return m_err_code = ERR_PARAM_TP;
        }
        if (id.asString().empty()) {
            m_err_msg = "expect nonempty territory identifiers";
            return m_err_code = ERR_PARAM;
        }
    }
    Json::Value body(Json::objectValue);
    body["territory_ids"] = territory_ids;
    body["filename"] = filename;
    return submit_address_book_export_v5("export-by-area-ids", body);
}

int CRoute4Me::export_address_book_contacts_by_areas_v5(const Json::Value& filter)
{
    if (!filter.isObject()) {
        m_err_msg = "expect an export area filter as a JSON object";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value body(Json::objectValue);
    body["filter"] = filter;
    return submit_address_book_export_v5("export-by-areas", body);
}

int CRoute4Me::add_route_notes(const char* route_id, const char* address_id, const char* input_data)
{
    if (!input_data) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect note text or a JSON object";
        return m_err_code;
    }
    static const char *m[] = {"route_id", "address_id", "dev_lat", "dev_lng", "device_type"};
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["route_id"] = route_id;
    props["address_id"] = address_id;
    props["dev_lat"] = 0;
    props["dev_lng"] = 1;
    props["device_type"] = "iphone";
    if(!validate(props, CRoute4Me::add_address_notes_req, sizeof(CRoute4Me::add_address_notes_req)/sizeof(CRoute4Me::key2tp),
                 m, sizeof(m)/sizeof(const char*)))
        return m_err_code;
    // Preserve plain-text notes unless the entire input is a JSON object.
    Json::Value body(input_data);
    Json::CharReaderBuilder reader;
    reader["allowComments"] = false;
    reader["allowTrailingCommas"] = false;
    reader["collectComments"] = false;
    reader["failIfExtra"] = true;
    Json::Value object;
    std::string errors;
    std::istringstream stream(input_data);
    if (Json::parseFromStream(reader, stream, &object, &errors) && object.isObject())
        body.swap(object);
    request(CRoute4Me::REQ_POST, CRoute4Me::R4_ADD_ROUTE_NOTES, props, body);
    return m_err_code;
}

int CRoute4Me::request_custom_note_types_v5(ReqType method, const Json::Value& definition)
{
    return request_custom_note_types(method, "https://wh.route4me.com/modules/api/v5.0/custom-note-type", definition);
}

int CRoute4Me::request_custom_note_types(ReqType method, const char* url, const Json::Value& definition)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    if (method == REQ_POST && !definition.isObject()) {
        m_err_msg = "expect a custom note type definition as a JSON object";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value body(definition);
    if (!request_json(method, url, query, body, JsonResponseMode::strict))
        return m_err_code;
    if (method == REQ_GET ? !m_json_resp.isArray() : !m_json_resp.isObject()) {
        m_err_msg = "unexpected custom note type response shape";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::request_custom_note_types_v4(ReqType method, const Json::Value& definition)
{
    const int result = request_custom_note_types(method, "https://api.route4me.com/api.v4/note_custom_types.php", definition);
    if (result != 0 || method == REQ_GET)
        return result;
    const auto& reply = m_json_resp;
    if (!reply["result"].isString()) {
        m_err_msg = "expect a custom note type result";
        return m_err_code = ERR_JSON;
    }
    if (reply["result"].asString() != "OK") {
        m_err_msg = "custom note type operation was rejected";
        return m_err_code = ERR_API;
    }
    if (reply["affected"].type() != Json::intValue && reply["affected"].type() != Json::uintValue) {
        m_err_msg = "expect an integer affected count";
        return m_err_code = ERR_JSON;
    }
    return 0;
}

int CRoute4Me::get_custom_note_types_v4()
{
    return request_custom_note_types_v4(REQ_GET, Json::Value());
}

int CRoute4Me::create_custom_note_type_v4(const Json::Value& definition)
{
    return request_custom_note_types_v4(REQ_POST, definition);
}

int CRoute4Me::delete_custom_note_type_v4(Json::Int64 id)
{
    if (id <= 0) {
        m_err_msg = "expect a positive custom note type ID";
        return m_err_code = ERR_PARAM;
    }
    Json::Value body(Json::objectValue);
    body["id"] = id;
    return request_custom_note_types_v4(REQ_DELETE, body);
}

int CRoute4Me::get_custom_note_types_v5()
{
    return request_custom_note_types_v5(REQ_GET, Json::Value());
}

int CRoute4Me::create_custom_note_type_v5(const Json::Value& definition)
{
    return request_custom_note_types_v5(REQ_POST, definition);
}

int CRoute4Me::request_note_v5(NoteOperation operation, const char* id, const Json::Value& data,
                              const Json::Value& options)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    const bool bulk = operation == NoteOperation::bulk_create;
    const bool custom = operation == NoteOperation::types || operation == NoteOperation::create_type;
    const bool collection = operation == NoteOperation::by_route || operation == NoteOperation::by_destination;
    const bool item = operation == NoteOperation::get || operation == NoteOperation::update || operation == NoteOperation::erase;
    const bool post = operation == NoteOperation::create || bulk || operation == NoteOperation::update || operation == NoteOperation::create_type;
    if (m_key.empty() || ((item || collection) && (!id || !*id))) {
        m_err_msg = "expect API key and nonempty note, route or destination identifier";
        return m_err_code = ERR_PARAM;
    }
    if (!options.isObject() || (post && !data.isObject())) {
        m_err_msg = "expect note body and query objects";
        return m_err_code = ERR_PARAM_TP;
    }
    const auto note_fields = [](const Json::Value& value) {
        return value.isObject() && value.isMember("route_id") && value["route_id"].isString() &&
            !value["route_id"].asString().empty() && value.isMember("strNoteContents") &&
            value["strNoteContents"].isString() && !value["strNoteContents"].asString().empty();
    };
    bool body_valid = true;
    if (operation == NoteOperation::create) body_valid = note_fields(data);
    if (bulk) {
        body_valid = data.isMember("notes") && data["notes"].isArray() && !data["notes"].empty();
        if (body_valid) for (const auto& note : data["notes"]) body_valid = body_valid && note_fields(note);
    }
    if (operation == NoteOperation::create_type) {
        body_valid = data.isMember("note_custom_type") && data["note_custom_type"].isString() &&
            !data["note_custom_type"].asString().empty() && data.isMember("note_custom_type_values") &&
            data["note_custom_type_values"].isArray() && !data["note_custom_type_values"].empty();
        if (body_valid) for (const auto& value : data["note_custom_type_values"]) body_valid = body_valid && value.isString();
    }
    if (!body_valid) {
        m_err_msg = "expect required note fields or custom type name and values";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value query(options);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isObject() || it->isArray()) {
            m_err_msg = "expect scalar note query param: " + it.name();
            return m_err_code = ERR_PARAM_TP;
        }
        if (it.name() == "page" || it.name() == "per_page") {
            if ((it->type() != Json::intValue && it->type() != Json::uintValue) ||
                    (it->type() == Json::intValue && it->asInt64() <= 0) ||
                    (it->type() == Json::uintValue && it->asUInt64() == 0)) {
                m_err_msg = "expect positive integer note pagination";
                return m_err_code = ERR_PARAM_TP;
            }
        }
        if (it->isNumeric()) *it = it->asString();
    }
    if (!validate(query)) return m_err_code;
    std::string url("https://wh.route4me.com/modules/api/v5.0/notes");
    if (bulk) url += "/bulk-create";
    else if (custom) url += "/custom-types";
    else if (operation == NoteOperation::by_route) url += "/route";
    else if (operation == NoteOperation::by_destination) url += "/destination";
    if (item || collection) {
        std::string encoded;
        if (!encode_path_segment(m_curl, id, encoded)) {
            m_err_msg = "cannot encode note request identifier";
            return m_err_code = ERR_CURL;
        }
        url += "/" + encoded;
    }
    const auto method = post ? REQ_POST : operation == NoteOperation::erase ? REQ_DELETE : REQ_GET;
    Json::Value body(data);
    if (!request_json(method, url.c_str(), query, body, JsonResponseMode::strict)) return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (!reply.isObject()) {
        m_err_msg = "expect a note response object";
        return m_err_code = ERR_JSON;
    }
    if (custom || bulk || operation == NoteOperation::erase) {
        if (!reply["status"].isBool()) {
            m_err_msg = "expect a boolean note response status";
            return m_err_code = ERR_JSON;
        }
        if (!reply["status"].asBool()) {
            m_err_msg = "note operation failed";
            return m_err_code = ERR_API;
        }
    }
    if ((custom || collection) && !reply["data"].isArray()) {
        m_err_msg = "expect a note response data array";
        return m_err_code = ERR_JSON;
    }
    if (bulk && reply.isMember("async") && !reply["async"].isBool()) {
        m_err_msg = "expect a boolean note async flag";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::create_note_v5(const Json::Value& data)
{
    return request_note_v5(NoteOperation::create, nullptr, data);
}

int CRoute4Me::bulk_create_notes_v5(const Json::Value& data)
{
    return request_note_v5(NoteOperation::bulk_create, nullptr, data);
}

int CRoute4Me::get_note_v5(const char* note_id)
{
    return request_note_v5(NoteOperation::get, note_id, Json::Value());
}

int CRoute4Me::update_note_v5(const char* note_id, const Json::Value& data)
{
    return request_note_v5(NoteOperation::update, note_id, data);
}

int CRoute4Me::delete_note_v5(const char* note_id)
{
    return request_note_v5(NoteOperation::erase, note_id, Json::Value());
}

int CRoute4Me::get_notes_by_route_v5(const char* route_id, const Json::Value& options)
{
    return request_note_v5(NoteOperation::by_route, route_id, Json::Value(), options);
}

int CRoute4Me::get_notes_by_destination_v5(const char* destination_id, const Json::Value& options)
{
    return request_note_v5(NoteOperation::by_destination, destination_id, Json::Value(), options);
}

int CRoute4Me::get_notes_custom_types_v5()
{
    return request_note_v5(NoteOperation::types, nullptr, Json::Value());
}

int CRoute4Me::create_notes_custom_type_v5(const Json::Value& definition)
{
    return request_note_v5(NoteOperation::create_type, nullptr, definition);
}

int CRoute4Me::request_route_custom_data_v5(ReqType method, const char* route_id, const Json::Value& data,
                                           const char* collection_path)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    const bool item = collection_path == nullptr;
    if (m_key.empty() || (item && (!route_id || !*route_id))) {
        m_err_msg = "expect API key and nonempty route identifier";
        return m_err_code = ERR_PARAM;
    }
    const auto dictionary = [](const Json::Value& value) {
        if (!value.isObject()) return false;
        for (const auto& field : value)
            if (!field.isString() && !field.isNull()) return false;
        return true;
    };
    if (method == REQ_PUT && !dictionary(data)) {
        m_err_msg = "expect route custom data as a dictionary of strings or nulls";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value body;
    if (method == REQ_PUT) body = data;
    if (method == REQ_POST) {
        bool valid = data.isArray() && !data.empty();
        if (valid) for (const auto& id : data) valid = valid && id.isString() && !id.asString().empty();
        if (!valid) {
            m_err_msg = "expect a nonempty array of nonempty route ID strings";
            return m_err_code = ERR_PARAM_TP;
        }
        body["route_ids"] = data;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    std::string url("https://wh.route4me.com/modules/api/v5.0/routes/");
    if (item) {
        std::string encoded;
        if (!encode_path_segment(m_curl, route_id, encoded)) {
            m_err_msg = "cannot encode custom-data route identifier";
            return m_err_code = ERR_CURL;
        }
        url += encoded + "/custom-data";
    } else {
        url += "custom-data/";
        url += collection_path;
    }
    // A user-defined dictionary key named "errors" is ordinary custom data.
    // Only these two endpoints opt out of the generic top-level error check.
    if (!request_json(method, url.c_str(), query, body,
                      item ? JsonResponseMode::dictionary : JsonResponseMode::strict)) return m_err_code;
    const Json::Value& reply = m_json_resp;
    bool valid = false;
    if (item) {
        valid = dictionary(reply);
        if (!valid && reply.isObject() && reply.isMember("errors")) {
            m_err_msg = "route4me API errors in custom-data response";
            return m_err_code = ERR_API;
        }
    } else if (method == REQ_POST) {
        valid = reply.isObject() && (reply["data"].isObject() || reply["data"].isArray());
    } else {
        valid = reply.isArray();
        if (valid) for (const auto& key : reply) valid = valid && key.isString();
    }
    if (!valid) {
        m_err_msg = "unexpected route custom-data response shape";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_route_custom_data_v5(const char* route_id)
{
    return request_route_custom_data_v5(REQ_GET, route_id, Json::Value());
}

int CRoute4Me::update_route_custom_data_v5(const char* route_id, const Json::Value& data)
{
    return request_route_custom_data_v5(REQ_PUT, route_id, data);
}

int CRoute4Me::get_bulk_route_custom_data_v5(const Json::Value& route_ids)
{
    return request_route_custom_data_v5(REQ_POST, nullptr, route_ids, "bulk");
}

int CRoute4Me::get_route_custom_data_keys_v5()
{
    return request_route_custom_data_v5(REQ_GET, nullptr, Json::Value(), "keys");
}

int CRoute4Me::request_route_destination_write_v5(ReqType method, const char* destination_id, const Json::Value& data)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    const bool remove = method == REQ_DELETE;
    if (m_key.empty() || (remove && (!destination_id || !*destination_id))) {
        m_err_msg = "expect API key and nonempty destination ID";
        return m_err_code = ERR_PARAM;
    }
    if (!remove && !data.isObject()) {
        m_err_msg = "expect a destination update object";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    std::string url("https://wh.route4me.com/modules/api/v5.0/route-destinations");
    if (remove) {
        std::string encoded;
        if (!encode_path_segment(m_curl, destination_id, encoded)) {
            m_err_msg = "cannot encode route destination ID";
            return m_err_code = ERR_CURL;
        }
        url += "/" + encoded;
    }
    Json::Value body(data);
    if (!request_json(method, url.c_str(), query, body, JsonResponseMode::strict)) return m_err_code;
    if (!m_json_resp.isObject()) {
        m_err_msg = "expect a route destination response object";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::update_route_destination_v5(const Json::Value& data)
{
    return request_route_destination_write_v5(REQ_PUT, nullptr, data);
}

int CRoute4Me::delete_route_destination_v5(const char* destination_id)
{
    return request_route_destination_write_v5(REQ_DELETE, destination_id, Json::Value());
}

int CRoute4Me::get_route_notes(const char* route_id, const char* route_destination_id)
{
    Json::Value props(Json::objectValue);
    static const char *m[] = {"route_id", "route_destination_id"};
    props["api_key"] = m_key;
    props["route_id"] = route_id;
    props["route_destination_id"] = route_destination_id;
    if(!validate(props, CRoute4Me::get_route_address_req, sizeof(CRoute4Me::get_route_address_req)/sizeof(CRoute4Me::key2tp),
                 m, sizeof(m)/sizeof(const char*)))
        return m_err_code;
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ADDRESS_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::set_gps(Json::Value& props)
{
    static const char *m[] = {"format", "member_id", "route_id", "course", "speed", "lat", "lng", "device_type", "device_guid"};
    props["api_key"] = m_key;
    if(!validate(props, CRoute4Me::set_gps_req, sizeof(CRoute4Me::set_gps_req)/sizeof(CRoute4Me::key2tp), m, sizeof(m)/sizeof(const char*)))
        return m_err_code;
    Json::Value null;
    request(CRoute4Me::REQ_POST, CRoute4Me::R4_SET_GPS_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::add_avoidance_zone(const char * territory_id, Json::Value& body)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["territory_id"] = territory_id;

    if (!validate(props)) {
        return m_err_code;
    }

    request(CRoute4Me::REQ_POST, CRoute4Me::R4_AVOIDANCE_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::get_avoidance_zone(const char * territory_id)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["territory_id"] = territory_id;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_AVOIDANCE_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::get_avoidance_zones()
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;

    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_AVOIDANCE_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::get_avoidance_zones_v5()
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    Json::Value body;
    request_json(REQ_GET, "https://wh.route4me.com/modules/api/v5.0/avoidance", query, body);
    return m_err_code;
}

int CRoute4Me::update_avoidance_zone(const char * territory_id, Json::Value& body)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["territory_id"] = territory_id;
    if (!validate(props)) {
        return m_err_code;
    }
    request(CRoute4Me::REQ_PUT, CRoute4Me::R4_AVOIDANCE_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::remove_avoidance_zone(const char * territory_id)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["territory_id"] = territory_id;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_DELETE, CRoute4Me::R4_AVOIDANCE_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::add_territory(Json::Value& body)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;

    if (!validate(props)) {
        return m_err_code;
    }

    request(CRoute4Me::REQ_POST, CRoute4Me::R4_TERRITORY_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::get_territory(const char * territory_id)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["territory_id"] = territory_id;

    if (!validate(props)) {
        return m_err_code;
    }

    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_TERRITORY_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::update_territory(const char* territory_id, const Json::Value& data)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props))
        return m_err_code;
    if (!territory_id || !*territory_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect param: territory_id";
        return m_err_code;
    }
    if (!data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect territory data as a JSON object";
        return m_err_code;
    }

    props["territory_id"] = territory_id;
    Json::Value body = data;
    request_json(REQ_PUT, R4_TERRITORY_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::create_automatic_territories_job(const Json::Value& data)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props))
        return m_err_code;
    if (!data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect automatic territory data as a JSON object";
        return m_err_code;
    }
    if (!data.isMember("addresses")) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect param: addresses";
        return m_err_code;
    }
    if (!data["addresses"].isArray() ||
        (data.isMember("mode") && !data["mode"].isNumeric()) ||
        (data.isMember("params") && !data["params"].isArray())) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect addresses and params as arrays and mode as a number";
        return m_err_code;
    }
    for (const Json::Value& address : data["addresses"]) {
        if (!address.isObject() || !address["id"].isString() ||
            !address["lat"].isNumeric() || !address["lng"].isNumeric()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect each address to contain a string id and numeric lat and lng";
            return m_err_code;
        }
    }

    Json::Value body = data;
    if (!body.isMember("mode"))
        body["mode"] = 0;
    if (!body.isMember("params"))
        body["params"] = Json::Value(Json::arrayValue);
    request_json(REQ_POST, R5_AUTOMATIC_TERRITORIES_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::get_automatic_territories_job(const char* operation, const char* job_id)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props))
        return m_err_code;
    if (!job_id || !*job_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect param: job_id";
        return m_err_code;
    }
    std::string encoded_id;
    if (!encode_url_component(m_curl, job_id, encoded_id)) {
        m_err_code = ERR_CURL;
        m_err_msg = "cannot encode automatic territory job URL";
        return m_err_code;
    }
    // A dot-only identifier must still occupy one path component.
    if (encoded_id == ".")
        encoded_id = "%2E";
    else if (encoded_id == "..")
        encoded_id = "%2E%2E";
    const std::string url = std::string(R5_AUTOMATIC_TERRITORIES_HOST) +
                            "/job-tracker/" + operation + "/" + encoded_id;
    Json::Value body;
    request_json(REQ_GET, url.c_str(), props, body);
    return m_err_code;
}

int CRoute4Me::get_automatic_territories_job_status(const char* job_id)
{
    return get_automatic_territories_job("status", job_id);
}

int CRoute4Me::get_automatic_territories_job_result(const char* job_id)
{
    return get_automatic_territories_job("result", job_id);
}

int CRoute4Me::get_territories(bool include_addresses)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["addresses"] = include_addresses;
    if (!validate(props))
        return m_err_code;
    Json::Value body;
    request_json(REQ_GET, R5_TERRITORIES_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::get_all_territories() {
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;

    if (!validate(props)) {
        return m_err_code;
    }

    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_TERRITORY_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::remove_territory(const char* territory_id) {
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["territory_id"] = territory_id;

    if (!validate(props)) {
        return m_err_code;
    }

    Json::Value null;
    request(CRoute4Me::REQ_DELETE, CRoute4Me::R4_TERRITORY_HOST, props, null);
    return m_err_code;
}


int CRoute4Me::request_order_custom_user_field(ReqType method, const Json::Value& data)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props))
        return m_err_code;
    if (method != REQ_GET && !data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect order custom field data as a JSON object";
        return m_err_code;
    }
    Json::Value body(data);
    request_json(method, R4_ORDER_CUSTOM_FIELDS_HOST, props, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_order_custom_user_fields()
{
    return request_order_custom_user_field(REQ_GET, Json::Value());
}

int CRoute4Me::create_order_custom_user_field(const Json::Value& data)
{
    return request_order_custom_user_field(REQ_POST, data);
}

int CRoute4Me::update_order_custom_user_field(const Json::Value& data)
{
    return request_order_custom_user_field(REQ_PUT, data);
}

int CRoute4Me::delete_order_custom_user_field(Json::Int64 field_id)
{
    if (field_id <= 0) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect positive order custom field ID";
        return m_err_code;
    }
    Json::Value body(Json::objectValue);
    body["order_custom_field_id"] = field_id;
    return request_order_custom_user_field(REQ_DELETE, body);
}

int CRoute4Me::request_orders_v5(ReqType method, const char* path, const char* field_uuid, const Json::Value& data)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    if ((method == REQ_POST || method == REQ_PUT) && !data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect v5 order data as a JSON object";
        return m_err_code;
    }
    std::string url = std::string("https://wh.route4me.com/modules/api/v5.0/") + path;
    if (method == REQ_PUT || method == REQ_DELETE) {
        if (!field_uuid || !*field_uuid) {
            m_err_code = ERR_PARAM;
            m_err_msg = "expect nonempty order custom field UUID";
            return m_err_code;
        }
        std::string encoded;
        if (!encode_path_segment(m_curl, field_uuid, encoded)) {
            m_err_code = ERR_CURL;
            m_err_msg = "cannot encode order custom field URL";
            return m_err_code;
        }
        url += "/" + encoded;
    }
    Json::Value body(data);
    request_json(method, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_archived_orders_v5(const Json::Value& data)
{
    return request_orders_v5(REQ_POST, "orders/archive", nullptr, data);
}

int CRoute4Me::search_orders_platform(const Json::Value& data)
{
    return request_orders_v5(REQ_POST, "orders-platform", nullptr, data);
}

int CRoute4Me::request_order_batch_v5(ReqType method, const char* action, const Json::Value& data)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    Json::Value body(data);
    const std::string url = std::string("https://wh.route4me.com/modules/api/v5.0/orders-platform/") + action;
    request_json(method, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::request_order_batch_v5(ReqType method, const char* action, Json::Value&& body)
{
    // The caller already owns this body independently of the previous response.
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    const std::string url = std::string("https://wh.route4me.com/modules/api/v5.0/orders-platform/") + action;
    request_json(method, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

bool CRoute4Me::validate_batch_order_ids(const Json::Value& ids)
{
    if (!ids.isArray()) {
        m_err_msg = "expect an array of order IDs";
        m_err_code = ERR_PARAM_TP;
        return false;
    }
    if (ids.empty()) {
        m_err_msg = "expect nonempty order IDs";
        m_err_code = ERR_PARAM;
        return false;
    }
    for (const auto& id : ids) {
        const char *begin, *end;
        if (!id.getString(&begin, &end) || begin == end) {
            m_err_msg = "expect nonempty string order IDs";
            m_err_code = ERR_PARAM_TP;
            return false;
        }
    }
    return true;
}

int CRoute4Me::check_order_batch_status(bool allow_success)
{
    if (!m_json_resp.isObject()) {
        m_err_msg = "expect an order batch status object";
        return m_err_code = ERR_JSON;
    }
    const Json::Value& reply = m_json_resp;
    bool has_flag = false;
    bool accepted = true;
    if (reply.isMember("status")) {
        if (!reply["status"].isBool()) {
            m_err_msg = "expect a boolean order batch status";
            return m_err_code = ERR_JSON;
        }
        has_flag = true;
        accepted = reply["status"].asBool();
    }
    if (allow_success && reply.isMember("success")) {
        const auto& success = reply["success"];
        const bool binary_integer = (success.type() == Json::intValue && success.asInt64() >= 0 && success.asInt64() <= 1) ||
                                    (success.type() == Json::uintValue && success.asUInt64() <= 1);
        if (!success.isBool() && !binary_integer) {
            m_err_msg = "expect a boolean or 0/1 order batch success flag";
            return m_err_code = ERR_JSON;
        }
        has_flag = true;
        accepted = accepted && success.asBool();
    }
    if (!has_flag || (reply.isMember("async") && !reply["async"].isBool())) {
        m_err_msg = "expect an order batch result flag and optional boolean async";
        return m_err_code = ERR_JSON;
    }
    if (!accepted) {
        m_err_msg = "order batch operation failed";
        return m_err_code = ERR_API;
    }
    return m_err_code;
}

int CRoute4Me::batch_create_orders_v5(const Json::Value& orders)
{
    if (!orders.isArray()) {
        m_err_msg = "expect an array of order objects";
        return m_err_code = ERR_PARAM_TP;
    }
    if (orders.empty()) {
        m_err_msg = "expect nonempty orders";
        return m_err_code = ERR_PARAM;
    }
    for (const auto& order : orders) {
        if (!order.isObject()) {
            m_err_msg = "expect order objects";
            return m_err_code = ERR_PARAM_TP;
        }
    }
    Json::Value body(Json::objectValue);
    body["data"] = orders;
    if (request_order_batch_v5(REQ_POST, "batch-create", std::move(body)) != 0) return m_err_code;
    return check_order_batch_status();
}

int CRoute4Me::batch_delete_orders_v5(const Json::Value& order_ids)
{
    if (!validate_batch_order_ids(order_ids)) return m_err_code;
    Json::Value body(Json::objectValue);
    body["order_ids"] = order_ids;
    if (request_order_batch_v5(REQ_POST, "batch-delete", std::move(body)) != 0) return m_err_code;
    return check_order_batch_status();
}

int CRoute4Me::batch_update_orders_v5(const Json::Value& order_ids, const Json::Value& changes)
{
    if (!validate_batch_order_ids(order_ids)) return m_err_code;
    if (!changes.isObject()) {
        m_err_msg = "expect order changes as a JSON object";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value body(Json::objectValue);
    body["order_ids"] = order_ids;
    body["data"] = changes;
    if (request_order_batch_v5(REQ_POST, "batch-update", std::move(body)) != 0) return m_err_code;
    if (!m_json_resp.isArray()) {
        m_err_msg = "expect an order array in the batch update response";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::batch_update_orders_by_filters_v5(const Json::Value& selection)
{
    if (!selection.isObject() || !selection.isMember("data") || !selection["data"].isObject()) {
        m_err_msg = "expect a filtered order update object containing data";
        return m_err_code = ERR_PARAM_TP;
    }
    if (!selection.isMember("search") && !selection.isMember("filters")) {
        m_err_msg = "expect explicit order search or filters";
        return m_err_code = ERR_PARAM;
    }
    for (const char* name : {"search", "filters"}) {
        if (selection.isMember(name) && !selection[name].isObject()) {
            m_err_msg = "expect search and filters as JSON objects";
            return m_err_code = ERR_PARAM_TP;
        }
    }
    if (request_order_batch_v5(REQ_PUT, "batch-update/filter", selection) != 0) return m_err_code;
    return check_order_batch_status(true);
}

int CRoute4Me::get_order_groups_v5(const Json::Value& data)
{
    return request_orders_v5(REQ_POST, "orders/aggregation/combined", nullptr, data);
}

int CRoute4Me::assign_optimization_profile_to_order_group_v5(const std::string& profile_id, const std::string& group_id)
{
    if (profile_id.empty() || group_id.empty()) {
        m_err_msg = "optimization profile ID and order group ID are required";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    query["api_key"] = m_key;
    Json::Value body(Json::objectValue);
    body["optimization_profile_id"] = profile_id;
    body["group_id"] = group_id;
    request_json(REQ_POST, "https://wh.route4me.com/modules/api/v5.0/orders/aggregation/assign-optimization-profile",
                 query, body, JsonResponseMode::raw);
    return m_err_code;
}

int CRoute4Me::get_order_history_v5()
{
    return get_order_history_v5(Json::Value(Json::objectValue));
}

int CRoute4Me::get_order_history_v5(const Json::Value& options)
{
    if (!validate(options))
        return m_err_code;
    if ((options.isMember("order_id") && !options["order_id"].isIntegral()) ||
        (options.isMember("tracking_number") && !options["tracking_number"].isString())) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect integer order_id and string tracking_number";
        return m_err_code;
    }
    Json::Value query(options);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isArray() || it->isObject()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect scalar order history query param: " + it.name();
            return m_err_code;
        }
        if (it->isNumeric() || it->isBool())
            *it = it->asString();
    }
    Json::Value body;
    request_json(REQ_GET, "https://wh.route4me.com/modules/api/v5.0/orders/history", query, body,
                 JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_order_platform_custom_fields()
{
    return request_orders_v5(REQ_GET, "orders-platform/order-custom-user-fields", nullptr, Json::Value());
}

int CRoute4Me::create_order_platform_custom_field(const Json::Value& data)
{
    return request_orders_v5(REQ_POST, "orders-platform/order-custom-user-fields", nullptr, data);
}

int CRoute4Me::update_order_platform_custom_field(const char* field_uuid, const Json::Value& data)
{
    return request_orders_v5(REQ_PUT, "orders-platform/order-custom-user-fields", field_uuid, data);
}

int CRoute4Me::delete_order_platform_custom_field(const char* field_uuid)
{
    return request_orders_v5(REQ_DELETE, "orders-platform/order-custom-user-fields", field_uuid, Json::Value());
}

int CRoute4Me::get_order_custom_fields_v5()
{
    return request_orders_v5(REQ_GET, "order-custom-user-fields", nullptr, Json::Value());
}

int CRoute4Me::request_order_query_v4(ReqType method, const char* url,
                                    const Json::Value& options, const Json::Value& data)
{
    if (!validate(options))
        return m_err_code;
    Json::Value query(options);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isArray() || it->isObject()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect scalar order query param: " + it.name();
            return m_err_code;
        }
        if (it->isNumeric() || it->isBool())
            *it = it->asString();
    }
    Json::Value body(data);
    request_json(method, url, query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::filter_orders(const Json::Value& data)
{
    return filter_orders(data, Json::Value(Json::objectValue));
}

int CRoute4Me::filter_orders(const Json::Value& data, const Json::Value& options)
{
    if (!validate(options))
        return m_err_code;
    if (!data.isObject() || !data["filter"].isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect order filtering body with a JSON filter object";
        return m_err_code;
    }
    for (const char* name : {"limit", "offset"}) {
        if (!options.isMember(name))
            continue;
        const auto& value = options[name];
        if ((value.type() != Json::intValue && value.type() != Json::uintValue) ||
            (value.type() == Json::intValue && value.asInt64() < 0)) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = std::string("expect nonnegative integer order query param: ") + name;
            return m_err_code;
        }
    }
    return request_order_query_v4(REQ_POST, "https://api.route4me.com/api.v4/order.php", options, data);
}

int CRoute4Me::get_order_updates()
{
    return get_order_updates(Json::Value(Json::objectValue));
}

int CRoute4Me::get_order_updates(const Json::Value& options)
{
    if (!validate(options))
        return m_err_code;
    if (options.isMember("last_known_ts") && options["last_known_ts"].type() != Json::intValue &&
        options["last_known_ts"].type() != Json::uintValue) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect integer last_known_ts";
        return m_err_code;
    }
    return request_order_query_v4(REQ_GET, "https://api.route4me.com/api.v4/orders/changes.php", options, Json::Value());
}

int CRoute4Me::add_order(Json::Value& body)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props)) {
        return m_err_code;
    }
    request(CRoute4Me::REQ_POST, CRoute4Me::R4_ORDER_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::add_order_to_route(const char* route_id, Json::Value& body, int redirect)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["redirect"] = redirect;
    props["route_id"] = route_id;    
    if (!validate(props)) {
        return m_err_code;
    }
    request(CRoute4Me::REQ_PUT, CRoute4Me::R4_ROUTE_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::get_order(const char * order_id)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["order_id"] = order_id;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ORDER_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::get_all_orders()
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ORDER_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::remove_order(int redirect, Json::Value& order_ids)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["redirect"] = redirect;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value body;
    body["order_ids"] = order_ids;
    request(CRoute4Me::REQ_DELETE, CRoute4Me::R4_ORDER_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::update_order(int redirect, Json::Value &body)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["redirect"] = redirect;
    if (!validate(props)) {
        return m_err_code;
    }
    request(CRoute4Me::REQ_PUT, CRoute4Me::R4_ORDER_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::get_orders(int redirect, const char *date)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["redirect"] = redirect;
    props["day_added_YYMMDD"] = date;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ORDER_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::get_scheduled_orders(int redirect, const char *date)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["redirect"] = redirect;
    props["scheduled_for_YYMMDD"] = date;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ORDER_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::get_custom_orders(const char *fields, int offset, int limit)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["fields"] = fields;
    props["offset"] = offset;
    props["limit"] = limit;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ORDER_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::get_orders_query(const char *query, int offset, int limit)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["query"] =  query;
    props["offset"] = offset;
    props["limit"] = limit;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ORDER_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::run_optimization(const CAddressArray& addr, Json::Value& content)
{
    if(!validate(content))
        return m_err_code;
    Json::Value props;
    props["api_key"] = m_key;
    Json::Value parameters(content);
    for (const char* field : {"directions", "optimized_callback_url"})
    {
        if (parameters.isMember(field))
        {
            props[field] = parameters[field];
            parameters.removeMember(field);
        }
    }
    request_with_optimization_addresses(REQ_POST, R4_API_HOST, props, parameters, &addr.m_list);
    return m_err_code;
}

int CRoute4Me::get_optimization(const char* optimization_problem_id)
{
    Json::Value props;
    props["api_key"] = m_key;
    props["optimization_problem_id"] = optimization_problem_id;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_API_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::get_optimizations(const char* states, int limit, int offset)
{
    Json::Value props;
    props["api_key"] = m_key;
    props["state"] = states;
    props["limit"] = limit;
    props["offset"] = offset;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_API_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::update_optimization(const char* optimization_problem_id, const Json::Value& body,
                                  const Json::Value& options)
{
    if (!optimization_problem_id || !*optimization_problem_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "optimization_problem_id must be nonempty";
        return m_err_code;
    }
    if (!body.isObject() || !options.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect JSON object body and query options";
        return m_err_code;
    }
    Json::Value query(options);
    query["api_key"] = m_key;
    query["optimization_problem_id"] = optimization_problem_id;
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isArray() || it->isObject()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect scalar query param: " + it.name();
            return m_err_code;
        }
        if (it->isNumeric())
            *it = it->asString();
    }
    if (!validate(query))
        return m_err_code;
    Json::Value payload(body);
    request_json(REQ_PUT, R4_API_HOST, query, payload, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::add_hybrid_optimization_depots(const std::string& optimization_id, const Json::Value& depots,
                                             bool delete_old_depots)
{
    if (optimization_id.empty()) {
        m_err_msg = "expect a nonempty optimization ID";
        return m_err_code = ERR_PARAM;
    }
    if (!depots.isArray()) {
        m_err_msg = "expect an array of depot addresses";
        return m_err_code = ERR_PARAM_TP;
    }
    for (const auto& depot : depots) {
        if (!depot.isObject()) {
            m_err_msg = "expect each depot address to be a JSON object";
            return m_err_code = ERR_PARAM_TP;
        }
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["optimization_problem_id"] = optimization_id;
    if (!validate(query)) return m_err_code;
    Json::Value body(Json::objectValue);
    body["optimization_problem_id"] = optimization_id;
    body["delete_old_depots"] = delete_old_depots;
    body["new_depots"] = depots;
    if (!request_json(REQ_POST, "https://api.route4me.com/api/change_hybrid_optimization_depot.php",
                      query, body, JsonResponseMode::strict))
        return m_err_code;
    const auto& reply = m_json_resp;
    if (!reply.isObject() || !reply["status"].isBool()) {
        m_err_msg = "expect a boolean hybrid depot status";
        return m_err_code = ERR_JSON;
    }
    if (!reply["status"].asBool()) {
        m_err_msg = "hybrid depot change was rejected";
        return m_err_code = ERR_API;
    }
    return m_err_code;
}

int CRoute4Me::get_hybrid_optimization(const char* target_date_string, int timezone_offset_minutes)
{
    if (!target_date_string || !*target_date_string) {
        m_err_code = ERR_PARAM;
        m_err_msg = "target_date_string must be nonempty";
        return m_err_code;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["target_date_string"] = target_date_string;
    query["timezone_offset_minutes"] = timezone_offset_minutes;
    if (!validate(query))
        return m_err_code;
    Json::Value body;
    request_json(REQ_GET, "https://api.route4me.com/api.v4/hybrid_date_optimization.php", query, body,
                 JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::create_pod_workflow(const Json::Value& data)
{
    return request_pod_workflow(REQ_POST, nullptr, data);
}

int CRoute4Me::get_pod_workflows()
{
    return get_pod_workflows(Json::Value(Json::objectValue));
}

int CRoute4Me::get_pod_workflows(const Json::Value& options)
{
    return request_pod_workflow(REQ_GET, nullptr, options);
}

int CRoute4Me::get_pod_workflow(const std::string& workflow_guid)
{
    return request_pod_workflow(REQ_GET, &workflow_guid, Json::Value());
}

int CRoute4Me::update_pod_workflow(const std::string& workflow_guid, const Json::Value& data)
{
    return request_pod_workflow(REQ_PUT, &workflow_guid, data);
}

int CRoute4Me::delete_pod_workflow(const std::string& workflow_guid)
{
    return request_pod_workflow(REQ_DELETE, &workflow_guid, Json::Value());
}

int CRoute4Me::request_pod_workflow(ReqType method, const std::string* workflow_guid, const Json::Value& values)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (m_key.empty() || (workflow_guid && workflow_guid->empty())) {
        m_err_msg = "an API key and a nonempty GUID for item operations are required";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue), body;
    const bool list = method == REQ_GET && !workflow_guid;
    if (list) {
        if (!values.isObject()) {
            m_err_msg = "expect a POD workflow options object";
            return m_err_code = ERR_PARAM_TP;
        }
        for (auto it = values.begin(); it != values.end(); ++it) {
            const auto name = it.name();
            if (name == "api_key") continue;
            if (name == "per_page") {
                if (it->type() != Json::intValue && it->type() != Json::uintValue) {
                    m_err_msg = "POD per_page must be a JSON integer";
                    return m_err_code = ERR_PARAM_TP;
                }
                query[name] = it->asString();
            } else if (name == "cursor" || name == "search_query") {
                if (!it->isString()) {
                    m_err_msg = "POD cursor and search_query must be strings";
                    return m_err_code = ERR_PARAM_TP;
                }
                query[name] = *it;
            } else if (name == "order_by") {
                if (!it->isArray()) {
                    m_err_msg = "POD order_by must be an array of string pairs";
                    return m_err_code = ERR_PARAM_TP;
                }
                for (Json::ArrayIndex index = 0; index < it->size(); ++index) {
                    const auto& pair = (*it)[index];
                    if (!pair.isArray() || pair.size() != 2 || !pair[0].isString() || !pair[1].isString()) {
                        m_err_msg = "POD order_by entries must be two-string arrays";
                        return m_err_code = ERR_PARAM_TP;
                    }
                    const auto prefix = "order_by[" + std::to_string(index) + "]";
                    query[prefix + "[0]"] = pair[0];
                    query[prefix + "[1]"] = pair[1];
                }
            } else {
                m_err_msg = "unsupported POD workflow list option";
                return m_err_code = ERR_PARAM;
            }
        }
    } else if (method == REQ_POST || method == REQ_PUT) {
        if (!values.isObject()) {
            m_err_msg = "expect a POD workflow object";
            return m_err_code = ERR_PARAM_TP;
        }
        body = values;
    }
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    std::string url = "https://wh.route4me.com/modules/api/v5.0/workflows";
    if (workflow_guid) {
        std::string encoded;
        if (!encode_path_segment(m_curl, *workflow_guid, encoded)) {
            m_err_msg = "cannot encode POD workflow GUID";
            return m_err_code = ERR_CURL;
        }
        url += "/" + encoded;
    }
    if (!request_json(method, url.c_str(), query, body, JsonResponseMode::strict)) return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (method == REQ_DELETE) {
        if (!reply.isObject() || !reply["status"].isBool()) {
            m_err_msg = "expect a POD deletion object with boolean status";
            return m_err_code = ERR_JSON;
        }
        if (!reply["status"].asBool()) {
            m_err_msg = "POD workflow deletion failed";
            return m_err_code = ERR_API;
        }
    } else if (!reply.isObject() || (list ? !reply["data"].isArray() : !reply["data"].isObject())) {
        m_err_msg = "unexpected POD workflow data envelope";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::request_optimization_profile_v5(ReqType method, const char* profile_id,
                                              const Json::Value& data, const char* collection_path)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    if ((method == REQ_POST || method == REQ_PUT) && !data.isObject()) {
        m_err_msg = "expect optimization profile data as a JSON object";
        return m_err_code = ERR_PARAM_TP;
    }
    std::string url = "https://wh.route4me.com/modules/api/v5.0/optimization-profiles";
    if (collection_path) {
        url += collection_path;
    } else {
        if (!profile_id || !*profile_id) {
            m_err_msg = "expect a nonempty optimization profile ID";
            return m_err_code = ERR_PARAM;
        }
        std::string encoded;
        if (!encode_path_segment(m_curl, profile_id, encoded)) {
            m_err_msg = "cannot encode optimization profile URL";
            return m_err_code = ERR_CURL;
        }
        url += "/" + encoded;
    }
    Json::Value body(data);
    request_json(method, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_optimization_profiles_v5()
{
    return request_optimization_profile_v5(REQ_GET, nullptr, Json::Value(), "/data-list");
}

int CRoute4Me::get_optimization_profile_v5(const char* profile_id)
{
    return request_optimization_profile_v5(REQ_GET, profile_id, Json::Value());
}

int CRoute4Me::create_optimization_profile_v5(const Json::Value& data)
{
    return request_optimization_profile_v5(REQ_POST, nullptr, data, "");
}

int CRoute4Me::update_optimization_profile_v5(const char* profile_id, const Json::Value& data)
{
    return request_optimization_profile_v5(REQ_PUT, profile_id, data);
}

int CRoute4Me::delete_optimization_profile_v5(const char* profile_id)
{
    if (request_optimization_profile_v5(REQ_DELETE, profile_id, Json::Value()) != 0)
        return m_err_code;
    if (!m_json_resp.isObject() || !m_json_resp.isMember("status") || !m_json_resp["status"].isBool()) {
        m_err_msg = "expect a boolean optimization profile deletion status";
        return m_err_code = ERR_JSON;
    }
    if (!m_json_resp["status"].asBool()) {
        m_err_msg = "optimization profile deletion failed";
        return m_err_code = ERR_API;
    }
    return m_err_code;
}

int CRoute4Me::request_optimization_profile_entities_v5(const char* path, const Json::Value& data)
{
    if (!data.isObject()) {
        m_err_msg = "expect optimization profile entities as a JSON object";
        return m_err_code = ERR_PARAM_TP;
    }
    if (!data.isMember("items")) {
        m_err_msg = "expect optimization profile entity items";
        return m_err_code = ERR_PARAM;
    }
    if (!data["items"].isArray()) {
        m_err_msg = "expect optimization profile entity items as an array";
        return m_err_code = ERR_PARAM_TP;
    }
    if (data["items"].empty()) {
        m_err_msg = "expect nonempty optimization profile entity items";
        return m_err_code = ERR_PARAM;
    }
    for (const auto& item : data["items"]) {
        if (!item.isObject()) {
            m_err_msg = "expect optimization profile entity objects";
            return m_err_code = ERR_PARAM_TP;
        }
    }
    return request_optimization_profile_v5(REQ_POST, nullptr, data, path);
}

int CRoute4Me::save_optimization_profile_entities_v5(const Json::Value& data)
{
    return request_optimization_profile_entities_v5("/save-entities", data);
}

int CRoute4Me::delete_optimization_profile_entities_v5(const Json::Value& data)
{
    return request_optimization_profile_entities_v5("/delete-entities", data);
}

int CRoute4Me::predict_optimization_time(const Json::Value& body)
{
    if (!body.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect JSON object prediction body";
        return m_err_code;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    Json::Value payload(body);
    request_json(REQ_POST, "https://api.route4me.com/api.v4/predict-optimization-time.php", query, payload,
                 JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::remove_optimization(const Json::Value& fields)
{
    Json::Value props;
    props["api_key"] = m_key;
    if (!validate(props)) {

        return m_err_code;
    }
    Json::Value body(fields);
    request(CRoute4Me::REQ_DELETE, CRoute4Me::R4_API_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::remove_address_from_optimization(const char* address_id, const char * optimization_id)
{
    if (!address_id || !*address_id || !optimization_id || !*optimization_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "route_destination_id and optimization_problem_id must be nonempty";
        return m_err_code;
    }
    Json::Value props;
    props["api_key"] = m_key;
    props["optimization_problem_id"] = optimization_id;
    props["route_destination_id"] = address_id;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_DELETE, CRoute4Me::R4_ADDRESS_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::add_address_to_optimization(Json::Value body, const char *opt_id, bool reoptimize)
{
    Json::Value props;
    props["api_key"] = m_key;
    props["optimization_problem_id"] = opt_id;
    props["reoptimize"] = reoptimize;
    if (!validate(props)) {
        return m_err_code;
    }
    request(CRoute4Me::REQ_PUT, CRoute4Me::R4_API_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::reoptimize(const char *opt_id)
{
    Json::Value props;
    props["api_key"] = m_key;
    props["optimization_problem_id"] = opt_id;
    props["reoptimize"] = 1;
    if(!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_PUT, CRoute4Me::R4_API_HOST, props, null);
    return m_err_code;
}

int CRoute4Me::get_all_activities()
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["offset"] = 10;
    props["limit"] = 0;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ACTIVITIES, props, null);
    return m_err_code;
}

int CRoute4Me::get_team_activities(const char *route_id, const char *team)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["route_id"] = route_id;
    props["team"] = team;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ACTIVITIES, props, null);
    return m_err_code;
}

int CRoute4Me::log_custom_activity(const char *route_id, const char *activity_type,
                                   const char *activity_message)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["route_id"] = route_id;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value body(Json::objectValue);
    body["activity_type"] = activity_type;
    body["activity_message"] = activity_message;
    request(CRoute4Me::REQ_POST, CRoute4Me::R4_ACTIVITIES, props, body);
    return m_err_code;
}

int CRoute4Me::get_activities_by_type(const char *act_type)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["activity_type"] = act_type;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ACTIVITIES, props, null);
    return m_err_code;
}

int CRoute4Me::get_activity_feed()
{
    return get_activity_feed(Json::Value(Json::objectValue));
}

int CRoute4Me::request_account_object(const char* endpoint, const char* shape_error)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    query["api_key"] = m_key;
    Json::Value body;
    request_json(REQ_GET, endpoint, query, body, JsonResponseMode::strict);
    if (m_err_code == 0 && !m_json_resp.isObject()) {
        m_err_msg = shape_error;
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_account_profile_v5()
{
    return request_account_object("https://wh.route4me.com/modules/api/v5.0/profile-api",
                                  "expect an account profile object");
}

int CRoute4Me::get_member_capabilities_v4()
{
    return request_account_object("https://api.route4me.com/api/member/capabilities.php",
                                  "expect a member capabilities object");
}

int CRoute4Me::get_auth_history_config_v5()
{
    return request_account_object("https://wh.route4me.com/modules/api/v5.0/auth-history/apiconf",
                                  "expect an authentication history configuration object");
}

int CRoute4Me::get_member_configuration_settings_v5()
{
    if (request_account_object("https://wh.route4me.com/modules/api/v5.0/member-configuration-settings",
                               "expect a member configuration object") != 0)
        return m_err_code;
    const auto& settings = m_json_resp;
    if (!settings["data"].isArray()) {
        m_err_msg = "expect an array of member configuration settings";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_account_preferred_unit_v5(std::string& unit)
{
    if (get_account_profile_v5() != 0)
        return m_err_code;
    const Json::Value& profile = m_json_resp;
    const auto& owner = profile["root_member_id"];
    if (!((owner.type() == Json::intValue && owner.asInt64() > 0) ||
          (owner.type() == Json::uintValue && owner.asUInt64() > 0))) {
        m_err_msg = "expect a positive integer root_member_id in the account profile";
        return m_err_code = ERR_JSON;
    }
    if (get_user_v4(owner.asString()) != 0)
        return m_err_code;
    const Json::Value& member = m_json_resp;
    if (!member.isObject() || !member["preferred_units"].isString()) {
        m_err_msg = "expect preferred_units as a string in the owner record";
        return m_err_code = ERR_JSON;
    }
    unit = member["preferred_units"].asString();
    return 0;
}

int CRoute4Me::get_account_activities(int offset, int limit)
{
    if (offset < 0 || limit < 0) {
        m_err_code = ERR_PARAM;
        m_err_msg = "offset and limit must be non-negative";
        return m_err_code;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["offset"] = offset;
    query["limit"] = limit;
    if (!validate(query))
        return m_err_code;
    Json::Value body;
    request_json(REQ_GET, "https://wh.route4me.com/modules/api/v5.0/activity/feed", query, body);
    return m_err_code;
}

int CRoute4Me::get_activity_feed(const Json::Value& filters)
{
    if (!validate(filters))
        return m_err_code;

    static const char* string_fields[] = {
        "route_id", "activity_type", "device_id", "team", "activity_message"
    };
    for (const char* field : string_fields) {
        if (filters.isMember(field) && !filters[field].isString()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = std::string("expect string param: ") + field;
            return m_err_code;
        }
    }
    static const char* integer_fields[] = {"member_id", "limit", "offset", "start", "end"};
    for (const char* field : integer_fields) {
        if (filters.isMember(field)) {
            const auto type = filters[field].type();
            if (type != Json::intValue && type != Json::uintValue) {
                m_err_code = ERR_PARAM_TP;
                m_err_msg = std::string("expect integer param: ") + field;
                return m_err_code;
            }
        }
    }
    for (const char* field : {"limit", "offset"}) {
        if (filters.isMember(field) && !filters[field].isUInt64()) {
            m_err_code = ERR_PARAM;
            m_err_msg = std::string("expect non-negative param: ") + field;
            return m_err_code;
        }
    }

    Json::Value props(filters);
    props["api_key"] = m_key;
    for (auto it = props.begin(); it != props.end(); ++it) {
        if (it->isNull() || it->isArray() || it->isObject()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect scalar query param: " + it.name();
            return m_err_code;
        }
        // Preserve full-width integers when using the shared query serializer.
        if (it->type() == Json::intValue || it->type() == Json::uintValue)
            *it = it->asString();
    }
    Json::Value null;
    request_json(REQ_GET, R4_ACTIVITY_FEED, props, null);
    return m_err_code;
}

int CRoute4Me::get_oa_activity_event(const char* event_id)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!event_id || !*event_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect a nonempty activity event identifier";
        return m_err_code;
    }
    std::string encoded;
    if (!encode_url_component(m_curl, event_id, encoded)) {
        m_err_code = ERR_CURL;
        m_err_msg = "cannot encode activity event identifier";
        return m_err_code;
    }
    if (encoded == ".")
        encoded = "%2E";
    else if (encoded == "..")
        encoded = "%2E%2E";
    const std::string url = "https://oa.route4me.com/api/v1/feed/event/" + encoded;
    query["api_key"] = m_key;
    Json::Value body;
    request_json(REQ_GET, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_oa_activity_feed()
{
    return get_oa_activity_feed(Json::Value(Json::objectValue));
}

int CRoute4Me::get_oa_activity_feed(const Json::Value& filters)
{
    if (!validate(filters))
        return m_err_code;
    Json::Value query(filters);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        const std::string name = it.name();
        if (name == "api_key")
            continue;
        if (name == "from_ts" || name == "trim_ts" || name == "offset" || name == "limit") {
            if (it->type() != Json::intValue && it->type() != Json::uintValue) {
                m_err_code = ERR_PARAM_TP;
                m_err_msg = "expect integer param: " + name;
                return m_err_code;
            }
            if ((name == "offset" || name == "limit") && !it->isUInt64()) {
                m_err_code = ERR_PARAM;
                m_err_msg = "expect non-negative param: " + name;
                return m_err_code;
            }
            // Preserve the full integer width in the shared query serializer.
            *it = it->asString();
        } else if (name == "type") {
            if (!it->isString()) {
                m_err_code = ERR_PARAM_TP;
                m_err_msg = "expect string param: type";
                return m_err_code;
            }
        } else if (name == "hidden") {
            if (!it->isBool()) {
                m_err_code = ERR_PARAM_TP;
                m_err_msg = "expect boolean param: hidden";
                return m_err_code;
            }
            *it = it->asBool() ? "true" : "false";
        } else {
            m_err_code = ERR_PARAM;
            m_err_msg = "unsupported OA feed filter: " + name;
            return m_err_code;
        }
    }
    Json::Value body;
    request_json(REQ_GET, "https://oa.route4me.com/api/v1/feed/all", query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::log_activity(const char* route_id, const char* activity_type,
                          const char* activity_message)
{
    if (!route_id || !activity_type || !activity_message) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect route_id, activity_type and activity_message";
        return m_err_code;
    }
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props))
        return m_err_code;
    Json::Value body(Json::objectValue);
    body["route_id"] = route_id;
    body["activity_type"] = activity_type;
    body["activity_message"] = activity_message;
    request_json(REQ_POST, R4_ACTIVITY_FEED, props, body);
    return m_err_code;
}

int CRoute4Me::get_schedule_calendar()
{
    return get_schedule_calendar(Json::Value(Json::objectValue));
}

int CRoute4Me::get_schedule_calendar(const Json::Value& filters)
{
    if (!validate(filters))
        return m_err_code;
    for (const char* field : {"date_from_string", "date_to_string"}) {
        if (filters.isMember(field) && !filters[field].isString()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = std::string("expect string param: ") + field;
            return m_err_code;
        }
    }
    for (const char* field : {"member_id", "timezone_offset_minutes"}) {
        if (filters.isMember(field) && filters[field].type() != Json::intValue &&
            filters[field].type() != Json::uintValue) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = std::string("expect integer param: ") + field;
            return m_err_code;
        }
    }
    Json::Value props(filters);
    props["api_key"] = m_key;
    for (const char* field : {"orders", "ab", "routes_count"}) {
        if (props.isMember(field)) {
            if (!props[field].isBool()) {
                m_err_code = ERR_PARAM_TP;
                m_err_msg = std::string("expect boolean param: ") + field;
                return m_err_code;
            }
            props[field] = props[field].asBool() ? "true" : "false";
        }
    }
    for (auto it = props.begin(); it != props.end(); ++it) {
        if (it->isNull() || it->isArray() || it->isObject()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect scalar query param: " + it.name();
            return m_err_code;
        }
        if (it->isNumeric())
            *it = it->asString();
    }
    Json::Value body;
    request_json(REQ_GET, SCHEDULE_CALENDAR_SERVICE, props, body);
    return m_err_code;
}

int CRoute4Me::request_schedule_item(ReqType method, const char* endpoint, const char* id,
                                    const Json::Value& data, const char* suffix)
{
    if (!id || !*id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect a nonempty schedule or route identifier";
        return m_err_code;
    }
    if (method == REQ_PUT && !validate(data))
        return m_err_code;
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props))
        return m_err_code;
    std::string encoded_id;
    if (!encode_url_component(m_curl, id, encoded_id)) {
        m_err_code = ERR_CURL;
        m_err_msg = "cannot encode schedule request URL";
        return m_err_code;
    }
    if (encoded_id == ".")
        encoded_id = "%2E";
    else if (encoded_id == "..")
        encoded_id = "%2E%2E";
    const std::string url = std::string(endpoint) + "/" + encoded_id + suffix;
    Json::Value body(data);
    request_json(method, url.c_str(), props, body);
    return m_err_code;
}

int CRoute4Me::update_schedule(const char* schedule_uid, const Json::Value& data)
{
    return request_schedule_item(REQ_PUT, R5_SCHEDULES_HOST, schedule_uid, data);
}

int CRoute4Me::get_route_schedules()
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props))
        return m_err_code;
    Json::Value body;
    request_json(REQ_GET, R5_ROUTE_SCHEDULES_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::update_route_schedule(const char* route_id, const Json::Value& data)
{
    return request_schedule_item(REQ_PUT, R5_ROUTE_SCHEDULES_HOST, route_id, data);
}

int CRoute4Me::request_recurring_schedule(ReqType method, const char* endpoint, const char* id,
                                          const Json::Value& data, const Json::Value& options,
                                          const char* suffix)
{
    Json::Value query(options);
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    if (method != REQ_POST && (!id || !*id)) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect a nonempty schedule or route identifier";
        return m_err_code;
    }
    if ((method == REQ_PUT || method == REQ_POST) && !data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = method == REQ_PUT ? "expect route schedule replacement as a JSON object" :
                                       "expect recurring schedule data as a JSON object";
        return m_err_code;
    }
    std::string url(endpoint);
    if (method != REQ_POST) {
        std::string encoded;
        if (!encode_path_segment(m_curl, id, encoded)) {
            m_err_code = ERR_CURL;
            m_err_msg = "cannot encode recurring schedule URL";
            return m_err_code;
        }
        url += "/" + encoded + suffix;
    }
    Json::Value body(data);
    request_json(method, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::create_master_route(const Json::Value& data)
{
    if (request_recurring_schedule(REQ_POST,
            "https://wh.route4me.com/modules/api/v5.0/recurring-routes/master-routes", nullptr,
            data, Json::Value(Json::objectValue)) != 0)
        return m_err_code;
    if (!m_json_resp.isObject() || !m_json_resp.isMember("status") || !m_json_resp["status"].isBool()) {
        m_err_msg = "expect a boolean master route creation status";
        return m_err_code = ERR_JSON;
    }
    if (!m_json_resp["status"].asBool()) {
        m_err_msg = "master route creation failed";
        return m_err_code = ERR_API;
    }
    return m_err_code;
}

int CRoute4Me::create_route_schedule(const Json::Value& data)
{
    if (request_recurring_schedule(REQ_POST, R5_ROUTE_SCHEDULES_HOST, nullptr,
            data, Json::Value(Json::objectValue)) != 0)
        return m_err_code;
    if (!m_json_resp.isObject() || !m_json_resp.isMember("data") || !m_json_resp["data"].isArray()) {
        m_err_msg = "expect a route schedule data array";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::check_scheduled_route_copy(const char* route_id)
{
    if (request_recurring_schedule(REQ_GET,
            "https://wh.route4me.com/modules/api/v5.0/recurring-routes/scheduled-routes/is-copy",
            route_id, Json::Value(), Json::Value(Json::objectValue)) != 0)
        return m_err_code;
    if (!m_json_resp.isObject() || !m_json_resp.isMember("status") || !m_json_resp["status"].isBool()) {
        m_err_msg = "expect a boolean scheduled route copy result";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_schedules()
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    Json::Value body;
    request_json(REQ_GET, R5_SCHEDULES_HOST, query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::create_schedule(const Json::Value& data)
{
    return request_recurring_schedule(REQ_POST, R5_SCHEDULES_HOST, nullptr,
                                      data, Json::Value(Json::objectValue));
}

int CRoute4Me::delete_schedule(const char* schedule_uid, bool with_routes)
{
    Json::Value options(Json::objectValue);
    options["with_routes"] = with_routes ? "true" : "false";
    return request_recurring_schedule(REQ_DELETE, R5_SCHEDULES_HOST, schedule_uid,
                                      Json::Value(), options);
}

int CRoute4Me::get_scheduled_route_copies(const Json::Value& selection)
{
    return request_recurring_schedule(REQ_POST,
        "https://wh.route4me.com/modules/api/v5.0/recurring-routes/scheduled-routes/get-copies",
        nullptr, selection, Json::Value(Json::objectValue));
}

int CRoute4Me::get_schedule(const char* schedule_uid)
{
    return request_recurring_schedule(REQ_GET, R5_SCHEDULES_HOST, schedule_uid,
                                      Json::Value(), Json::Value(Json::objectValue));
}

int CRoute4Me::get_route_schedule(const char* route_id)
{
    return request_recurring_schedule(REQ_GET, R5_ROUTE_SCHEDULES_HOST, route_id,
                                      Json::Value(), Json::Value(Json::objectValue));
}

int CRoute4Me::get_route_schedule_preview(const char* route_id, const char* start, const char* end)
{
    if (!start || !*start || !end || !*end) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect nonempty preview start and end dates";
        return m_err_code;
    }
    Json::Value query(Json::objectValue);
    query["start"] = start;
    query["end"] = end;
    return request_recurring_schedule(REQ_GET, R5_ROUTE_SCHEDULES_HOST, route_id,
                                      Json::Value(), query, "/preview");
}

int CRoute4Me::replace_route_schedule(const char* route_id, const Json::Value& data)
{
    const std::string endpoint = std::string(R5_ROUTE_SCHEDULES_HOST) + "/replace";
    return request_recurring_schedule(REQ_PUT, endpoint.c_str(), route_id,
                                      data, Json::Value(Json::objectValue));
}

int CRoute4Me::delete_route_schedule(const char* route_id)
{
    return request_schedule_item(REQ_DELETE, R5_ROUTE_SCHEDULES_HOST, route_id, Json::Value());
}

int CRoute4Me::delete_route_schedule_items(const char* route_id)
{
    return request_schedule_item(REQ_DELETE, R5_ROUTE_SCHEDULES_HOST, route_id, Json::Value(), "/items");
}

int CRoute4Me::get_address_barcodes(const Json::Value& filters)
{
    if (!validate(filters))
        return m_err_code;
    Json::Value query(filters);
    query["api_key"] = m_key;
    if (query.isMember("cursor") && query["cursor"].isNull())
        query.removeMember("cursor");
    for (const char* field : {"route_id", "cursor"}) {
        if (query.isMember(field) && !query[field].isString()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = std::string("expect string param: ") + field;
            return m_err_code;
        }
    }
    for (const char* field : {"route_destination_id", "limit"}) {
        if (query.isMember(field) && query[field].type() != Json::intValue &&
            query[field].type() != Json::uintValue) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = std::string("expect integer param: ") + field;
            return m_err_code;
        }
    }
    if (query.isMember("limit") && query["limit"].type() == Json::intValue &&
        query["limit"].asInt64() < 0) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect nonnegative limit";
        return m_err_code;
    }
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isArray() || it->isObject()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect scalar query param: " + it.name();
            return m_err_code;
        }
        if (it->isNumeric())
            *it = it->asString();
    }
    Json::Value body;
    request_json(REQ_GET, address_barcodes_host, query, body);
    return m_err_code;
}

int CRoute4Me::save_address_barcodes(const Json::Value& data)
{
    if (!validate(data))
        return m_err_code;
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    Json::Value body(data);
    request_json(REQ_POST, address_barcodes_host, query, body);
    return m_err_code;
}

int CRoute4Me::get_team_users()
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    Json::Value body;
    request_json(REQ_GET, "https://wh.route4me.com/modules/api/v5.0/team/users",
                 query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::request_route_status(ReqType method, const char* route_id, const char* suffix,
                                   const Json::Value& data, const Json::Value& options)
{
    if (!options.isObject() || (method == REQ_POST && !data.isObject())) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect route status query and body objects";
        return m_err_code;
    }
    Json::Value query(options);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isObject() || it->isArray()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect scalar route status query param: " + it.name();
            return m_err_code;
        }
        if (it->isNumeric()) *it = it->asString();
    }
    if (!validate(query)) return m_err_code;
    std::string url("https://wh.route4me.com/modules/api/v5.0/route-status");
    if (route_id) {
        if (!*route_id) {
            m_err_code = ERR_PARAM;
            m_err_msg = "expect nonempty route ID";
            return m_err_code;
        }
        std::string encoded;
        if (!encode_path_segment(m_curl, route_id, encoded)) {
            m_err_code = ERR_CURL;
            m_err_msg = "cannot encode route status URL";
            return m_err_code;
        }
        url += "/" + encoded;
    } else if (std::strcmp(suffix, "/planned") != 0) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect nonempty route ID";
        return m_err_code;
    }
    url += suffix;
    Json::Value body(data);
    request_json(method, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::request_route_collection_v5(ReqType method, const char* path,
                                           const Json::Value& data, const Json::Value& options)
{
    if (!options.isObject() || (method == REQ_POST && !data.isObject())) {
        m_err_msg = "expect v5 route query and body objects";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value query(options);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isObject() || it->isArray()) {
            m_err_msg = "expect scalar v5 route query param: " + it.name();
            return m_err_code = ERR_PARAM_TP;
        }
        if (it->isNumeric()) *it = it->asString();
    }
    if (!validate(query)) return m_err_code;
    const std::string url = std::string("https://wh.route4me.com/modules/api/v5.0/routes") + path;
    Json::Value body(data);
    request_json(method, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::request_route_filter_lookup(bool lookup, const Json::Value& data)
{
    Json::Value body(data);
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    m_err_msg.clear();
    m_err_code = 0;
    if (m_key.empty()) {
        m_err_msg = "expect an API key";
        return m_err_code = ERR_PARAM;
    }
    if (!body.isObject()) {
        m_err_msg = "expect a route query object";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    const char* url = lookup
        ? "https://wh.route4me.com/modules/api/v5.0/routes/lookup-for-new-destination"
        : "https://wh.route4me.com/modules/api/v5.1/routes";
    if (!request_json(REQ_POST, url, query, body, JsonResponseMode::strict)) return m_err_code;
    if (lookup ? !m_json_resp.isArray()
               : (!m_json_resp.isObject() || !m_json_resp.isMember("data") || !m_json_resp["data"].isArray())) {
        m_err_msg = lookup ? "expect a route candidate array" : "expect a route object with a data array";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_routes_by_filter_v51(const Json::Value& data)
{
    return request_route_filter_lookup(false, data);
}

int CRoute4Me::lookup_routes_for_new_destination_v5(const Json::Value& data)
{
    return request_route_filter_lookup(true, data);
}

int CRoute4Me::insert_route_breaks(const Json::Value& data)
{
    const auto integer = [](const Json::Value& value) {
        return value.type() == Json::intValue || value.type() == Json::uintValue;
    };
    bool valid = data.isObject() && data.isMember("route_id") && data["route_id"].isArray() &&
                 data.isMember("breaks") && data["breaks"].isArray() &&
                 data.isMember("replace_existing_breaks") && data["replace_existing_breaks"].isBool();
    if (valid) {
        for (const auto& id : data["route_id"]) valid = valid && id.isString();
        for (const auto& entry : data["breaks"]) {
            if (!entry.isObject() || !entry.isMember("type") || !entry["type"].isString() ||
                    !entry.isMember("duration") || !integer(entry["duration"]) ||
                    !entry.isMember("params") || !entry["params"].isArray()) {
                valid = false;
                break;
            }
            for (const auto& param : entry["params"]) valid = valid && integer(param);
        }
    }
    if (!valid) {
        m_err_msg = "expect route_id string array, breaks with type/duration/params, and boolean replace_existing_breaks";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    Json::Value body(data);
    if (!request_json(REQ_POST, "https://wh.route4me.com/modules/api/v5.0/route-breaks",
                      query, body, JsonResponseMode::strict)) return m_err_code;
    if (!m_json_resp.isObject() || !m_json_resp.isMember("status") || !m_json_resp["status"].isBool()) {
        m_err_msg = "expect a boolean route break insertion status";
        return m_err_code = ERR_JSON;
    }
    if (!m_json_resp["status"].asBool()) {
        m_err_msg = "route break insertion failed";
        return m_err_code = ERR_API;
    }
    return m_err_code;
}

int CRoute4Me::get_routes_v5(const Json::Value& data, const Json::Value& options)
{
    return request_route_collection_v5(REQ_POST, "", data, options);
}

int CRoute4Me::get_routes_list_v5(const Json::Value& data, const Json::Value& options)
{
    return request_route_collection_v5(REQ_POST, "/list", data, options);
}

int CRoute4Me::rename_route(const std::string& route_id, const std::string& route_name)
{
    Json::Value fields(Json::objectValue);
    fields["route_id"] = route_id;
    fields["route_name"] = route_name;
    return request_legacy_route_form(false, fields);
}

int CRoute4Me::export_route_legacy(const std::string& route_id, const std::string& format)
{
    Json::Value fields(Json::objectValue);
    fields["route_id"] = route_id;
    fields["strExportFormat"] = format;
    return request_legacy_route_form(true, fields);
}

int CRoute4Me::request_legacy_route_form(bool raw_export, const Json::Value& fields)
{
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    m_err_code = 0;
    m_err_msg.clear();
    if (m_key.empty()) {
        m_err_msg = "expect an API key";
        return m_err_code = ERR_PARAM;
    }
    std::string form;
    for (auto it = fields.begin(); it != fields.end(); ++it) {
        const auto value = it->asString();
        if (value.empty()) {
            m_err_msg = "expect a nonempty route ID and name or export format";
            return m_err_code = ERR_PARAM;
        }
        std::string encoded;
        if (!encode_url_component(m_curl, value, encoded)) {
            m_err_msg = "cannot encode route form value";
            return m_err_code = ERR_CURL;
        }
        if (!form.empty()) form += '&';
        // Both callers provide fixed ASCII field names.
        form += it.name() + "=" + encoded;
    }
    Json::Value query(Json::objectValue), body;
    query["api_key"] = m_key;
    if (!raw_export) query["format"] = "json";
    const char* url = raw_export ? "https://api.route4me.com/actions/route/export_current_route.php"
                                : "https://api.route4me.com/actions/route/rename_route.php";
    if (!perform_request(REQ_POST, url, query, body, nullptr, nullptr, !raw_export,
                          raw_export ? JsonResponseMode::raw : JsonResponseMode::strict, &form)) return m_err_code;
    if (!raw_export) {
        const Json::Value& reply = m_json_resp;
        if (!reply.isObject() || !reply["success"].isBool()) {
            m_err_msg = "expect a boolean route rename success";
            return m_err_code = ERR_JSON;
        }
        if (!reply["success"].asBool()) {
            m_err_msg = "route rename failed";
            return m_err_code = ERR_API;
        }
    }
    return m_err_code;
}

int CRoute4Me::export_route_v5(const std::string& route_id, const std::string& format,
                              bool all_custom_fields, const std::vector<std::string>& columns)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    if (route_id.empty() || format.empty()) {
        m_err_msg = "expect a route ID and export format";
        return m_err_code = ERR_PARAM;
    }
    std::string id, value;
    if (!encode_path_segment(m_curl, route_id, id) || !encode_url_component(m_curl, format, value)) {
        m_err_msg = "cannot encode route export parameters";
        return m_err_code = ERR_CURL;
    }
    const std::string url = "https://wh.route4me.com/modules/api/v5.0/route-export/" + id + "/export";
    std::string form = "format=" + value;
    form += all_custom_fields ? "&all_custom_fields=True" : "&all_custom_fields=False";
    for (const auto& column : columns) {
        if (!encode_url_component(m_curl, column, value)) {
            m_err_msg = "cannot encode export column";
            return m_err_code = ERR_CURL;
        }
        form += "&columns=";
        form += value;
    }
    Json::Value body;
    // POSTFIELDS supplies the default URL-encoded form content type.
    perform_request(REQ_POST, url.c_str(), query, body, nullptr, nullptr, false, JsonResponseMode::raw, &form);
    return m_err_code;
}

int CRoute4Me::get_routes_web_v5(const Json::Value& options)
{
    if (!options.isObject()) {
        m_err_msg = "expect web route query object";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value query(options);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isObject() || it->isArray()) {
            m_err_msg = "expect scalar web route query param: " + it.name();
            return m_err_code = ERR_PARAM_TP;
        }
        if (it->isNumeric()) *it = it->asString();
    }
    if (!validate(query)) return m_err_code;
    Json::Value body;
    request_json(REQ_GET, "https://wh.route4me.com/modules/webapi/v5.0/routes",
                 query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_routes_paginated_v5(const Json::Value& options)
{
    return request_route_collection_v5(REQ_GET, "/paginate", Json::Value(), options);
}

int CRoute4Me::get_routes_fallback_paginated_v5(const Json::Value& options)
{
    return request_route_collection_v5(REQ_GET, "/fallback/paginate", Json::Value(), options);
}

int CRoute4Me::get_routes_fallback_v5(const Json::Value& options)
{
    return request_route_collection_v5(REQ_GET, "/fallback", Json::Value(), options);
}

int CRoute4Me::get_route_datatable_v5(const Json::Value& data)
{
    return request_route_collection_v5(REQ_POST, "/datatable", data, Json::Value(Json::objectValue));
}

int CRoute4Me::get_route_fallback_datatable_v5(const Json::Value& data)
{
    return request_route_collection_v5(REQ_POST, "/fallback/datatable", data, Json::Value(Json::objectValue));
}

int CRoute4Me::get_route_datatable_config_v5()
{
    return request_route_collection_v5(REQ_GET, "/datatable/config", Json::Value(), Json::Value(Json::objectValue));
}

int CRoute4Me::get_route_fallback_datatable_config_v5()
{
    return request_route_collection_v5(REQ_GET, "/fallback/datatable/config", Json::Value(), Json::Value(Json::objectValue));
}

int CRoute4Me::get_route_status(const char* route_id)
{
    return request_route_status(REQ_GET, route_id, "", Json::Value(), Json::Value(Json::objectValue));
}

int CRoute4Me::get_route_status_history(const char* route_id, const Json::Value& options)
{
    if (!options.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect route status history options as a JSON object";
        return m_err_code;
    }
    if (options.isMember("order_by") && (!options["order_by"].isString() ||
        (options["order_by"].asString() != "asc" && options["order_by"].asString() != "desc"))) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect order_by asc or desc";
        return m_err_code;
    }
    for (const char* field : {"start", "end"}) {
        if (options.isMember(field) && options[field].type() != Json::intValue &&
            options[field].type() != Json::uintValue) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = std::string("expect integer history timestamp: ") + field;
            return m_err_code;
        }
    }
    return request_route_status(REQ_GET, route_id, "/history", Json::Value(), options);
}

int CRoute4Me::update_route_status(const char* route_id, const Json::Value& data)
{
    return request_route_status(REQ_POST, route_id, "", data, Json::Value(Json::objectValue));
}

int CRoute4Me::rollback_route_status(const char* route_id)
{
    return request_route_status(REQ_GET, route_id, "/rollback", Json::Value(), Json::Value(Json::objectValue));
}

int CRoute4Me::set_routes_planned(const Json::Value& route_ids)
{
    if (!route_ids.isArray() || route_ids.empty()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect a nonempty route ID array";
        return m_err_code;
    }
    for (const auto& id : route_ids) {
        if (!id.isString() || id.asString().empty()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect nonempty string route IDs";
            return m_err_code;
        }
    }
    Json::Value body(Json::objectValue);
    body["route_ids"] = route_ids;
    return request_route_status(REQ_POST, nullptr, "/planned", body, Json::Value(Json::objectValue));
}

int CRoute4Me::update_route_stop_status(const Json::Value& destination_ids, const char* status)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (m_key.empty()) {
        m_err_msg = "an API key is required for route stop status";
        return m_err_code = ERR_PARAM;
    }
    if (!destination_ids.isArray() || destination_ids.empty()) {
        m_err_msg = "expect a nonempty destination ID array";
        return m_err_code = ERR_PARAM_TP;
    }
    for (const auto& id : destination_ids) {
        if (id.type() != Json::intValue && id.type() != Json::uintValue) {
            m_err_msg = "expect integer destination IDs";
            return m_err_code = ERR_PARAM_TP;
        }
    }
    if (!status || (std::string_view(status) != "Skipped" && std::string_view(status) != "Completed" &&
                    std::string_view(status) != "Failed" && std::string_view(status) != "Empty")) {
        m_err_msg = "expect stop status Skipped, Completed, Failed or Empty";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    Json::Value body(Json::objectValue);
    body["destination_ids"] = destination_ids;
    body["status"] = status;
    if (!request_json(REQ_POST, "https://wh.route4me.com/modules/api/v5.0/route-stop-status",
                      query, body, JsonResponseMode::strict)) return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (!reply.isObject() || !reply["status"].isBool()) {
        m_err_msg = "expect a boolean route stop status result";
        return m_err_code = ERR_JSON;
    }
    if (!reply["status"].asBool()) {
        m_err_msg = "route stop status update failed";
        return m_err_code = ERR_API;
    }
    return m_err_code;
}

int CRoute4Me::request_team_user(ReqType method, const char* user_id, const Json::Value& data)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    if ((method == REQ_POST || method == REQ_PATCH) && !data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect team user data as a JSON object";
        return m_err_code;
    }
    std::string url("https://wh.route4me.com/modules/api/v5.0/team/users");
    if (method != REQ_POST) {
        if (!user_id || !*user_id) {
            m_err_code = ERR_PARAM;
            m_err_msg = "expect nonempty team user ID";
            return m_err_code;
        }
        std::string encoded;
        if (!encode_path_segment(m_curl, user_id, encoded)) {
            m_err_code = ERR_CURL;
            m_err_msg = "cannot encode team user URL";
            return m_err_code;
        }
        url += "/" + encoded;
    }
    Json::Value body(data);
    request_json(method, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::create_team_user(const Json::Value& data)
{
    return request_team_user(REQ_POST, nullptr, data);
}

int CRoute4Me::get_team_user(const char* user_id)
{
    return request_team_user(REQ_GET, user_id, Json::Value());
}

int CRoute4Me::update_team_user(const char* user_id, const Json::Value& data)
{
    return request_team_user(REQ_PATCH, user_id, data);
}

int CRoute4Me::add_driver_skills(const char* user_id, const Json::Value& skills)
{
    if (!skills.isArray()) {
        m_err_msg = "expect driver skills as a JSON array";
        return m_err_code = ERR_PARAM_TP;
    }
    if (skills.empty()) {
        m_err_msg = "expect at least one driver skill";
        return m_err_code = ERR_PARAM;
    }
    std::string joined;
    bool first = true;
    for (const auto& skill : skills) {
        if (!skill.isString()) {
            m_err_msg = "expect each driver skill as a string";
            return m_err_code = ERR_PARAM_TP;
        }
        if (!first) joined += ',';
        first = false;
        joined += skill.asString();
    }
    Json::Value data(Json::objectValue);
    data["custom_data"]["driver_skills"] = joined;
    return update_team_user(user_id, data);
}

int CRoute4Me::delete_team_user(const char* user_id)
{
    return request_team_user(REQ_DELETE, user_id, Json::Value());
}

int CRoute4Me::bulk_create_team_users(const Json::Value& users, const char* conflicts)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    if (!users.isArray()) {
        m_err_msg = "expect team users as a JSON array";
        return m_err_code = ERR_PARAM_TP;
    }
    if (users.empty()) {
        m_err_msg = "expect at least one team user";
        return m_err_code = ERR_PARAM;
    }
    for (const auto& user : users) {
        if (!user.isObject()) {
            m_err_msg = "expect each team user as a JSON object";
            return m_err_code = ERR_PARAM_TP;
        }
    }
    if (conflicts) {
        const std::string rule(conflicts);
        if (rule != "fail" && rule != "overwrite" && rule != "skip") {
            m_err_msg = "expect conflicts to be fail, overwrite or skip";
            return m_err_code = ERR_PARAM;
        }
        query["conflicts"] = rule;
    }
    Json::Value body(Json::objectValue);
    body["users"] = users;
    request_json(REQ_POST, "https://wh.route4me.com/modules/api/v5.0/team/bulk-insert",
                 query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::register_account(const Json::Value& fields)
{
    return register_account(fields, Json::Value(Json::objectValue));
}

int CRoute4Me::register_account(const Json::Value& fields, const Json::Value& options)
{
    if (!validate(options))
        return m_err_code;
    if (!fields.isObject()) {
        m_err_msg = "expect registration form as a JSON object of strings";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value query(options);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isArray() || it->isObject() ||
            (it.name() == "plan" && !it->isString()) ||
            (it.name() == "member_type" && it->type() != Json::intValue && it->type() != Json::uintValue)) {
            m_err_msg = "expect scalar registration query options, string plan and integer member_type";
            return m_err_code = ERR_PARAM_TP;
        }
        if (it->isNumeric() || it->isBool())
            *it = it->asString();
    }
    Json::Value form(fields);
    if (form.isMember("format") && (!form["format"].isString() || form["format"].asString() != "json")) {
        m_err_msg = "registration format must be json";
        return m_err_code = ERR_PARAM;
    }
    form["format"] = "json";
    return post_registration_form("https://api.route4me.com/actions/register_action.php", query, form);
}

int CRoute4Me::register_for_webinar(const Json::Value& fields)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    if (!fields.isObject()) {
        m_err_msg = "expect webinar form as a JSON object of strings";
        return m_err_code = ERR_PARAM_TP;
    }
    for (const char* name : {"email_address", "first_name", "last_name", "phone_number",
                              "company_name", "member_id", "webiinar_date"}) {
        if (!fields.isMember(name)) {
            m_err_msg = std::string("expect webinar field: ") + name;
            return m_err_code = ERR_PARAM;
        }
    }
    return post_registration_form("https://api.route4me.com/actions/webinar_register.php", query, fields);
}

int CRoute4Me::post_registration_form(const char* url, Json::Value& query, const Json::Value& fields)
{
    for (auto it = fields.begin(); it != fields.end(); ++it) {
        if (!it->isString()) {
            m_err_msg = "expect registration form fields as strings";
            return m_err_code = ERR_PARAM_TP;
        }
    }
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    std::string encoded_form;
    for (auto it = fields.begin(); it != fields.end(); ++it) {
        std::string name, value;
        if (!encode_url_component(m_curl, it.name(), name) ||
            !encode_url_component(m_curl, it->asString(), value)) {
            m_err_msg = "cannot encode registration form";
            return m_err_code = ERR_CURL;
        }
        if (!encoded_form.empty()) encoded_form += '&';
        encoded_form += name + "=" + value;
    }
    Json::Value body;
    if (!perform_request(REQ_POST, url, query, body, nullptr, nullptr, true,
                          JsonResponseMode::strict, &encoded_form))
        return m_err_code;
    if (!m_json_resp.isObject() || !m_json_resp.isMember("status") || !m_json_resp["status"].isBool()) {
        m_err_msg = "expect boolean status in registration response";
        return m_err_code = ERR_JSON;
    }
    if (!m_json_resp["status"].asBool()) {
        m_err_msg = "registration failed";
        return m_err_code = ERR_API;
    }
    return m_err_code;
}

int CRoute4Me::get_user_v4(const std::string& member_id)
{
    if (member_id.empty()) {
        m_err_msg = "member_id is required";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    query["api_key"] = m_key;
    query["member_id"] = member_id;
    Json::Value body;
    request_json(REQ_GET, "https://api.route4me.com/api.v4/user.php", query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_drivers_v4()
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    Json::Value body;
    if (!request_json(REQ_GET, "https://api.route4me.com/api/drivers/view_drivers.php", query, body,
                      JsonResponseMode::strict))
        return m_err_code;
    if (!m_json_resp.isArray()) {
        m_err_msg = "expect a driver directory array";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_users_page_v4(int limit, int offset)
{
    if (limit < 0 || offset < 0) {
        m_err_msg = "limit and offset must be nonnegative";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    query["api_key"] = m_key;
    query["limit"] = limit;
    query["offset"] = offset;
    Json::Value body;
    request_json(REQ_GET, R4_USERS, query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_users()
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_USERS, props, null);
    return m_err_code;
}

int CRoute4Me::logout_oa_user(std::string session_cookie)
{
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    m_err_msg.clear();
    if (std::any_of(session_cookie.begin(), session_cookie.end(), [](unsigned char c) {
            return c < 0x20 || c == 0x7f;
        })) {
        m_err_msg = "OA session cookie contains a control character";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue), body;
    if (!validate(query)) return m_err_code;
    if (!session_cookie.empty()) session_cookie.insert(0, "Cookie: ");
    perform_request(REQ_GET, "https://oa.route4me.com/api/v1/user/logout", query, body, nullptr, nullptr,
                    true, JsonResponseMode::optional_json, nullptr, session_cookie.c_str());
    return m_err_code;
}

int CRoute4Me::login_oa_user(const std::string& email, const std::string& password)
{
    const bool missing_credentials = email.empty() || password.empty();
    Json::Value fields(Json::objectValue);
    if (!missing_credentials) {
        fields["email"] = email;
        fields["password"] = password;
    }
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    if (missing_credentials) {
        m_err_msg = "an email and password are required for OA login";
        return m_err_code = ERR_PARAM;
    }
    m_err_msg.clear();
    Json::Value query(Json::objectValue);
    if (!validate(query)) return m_err_code;
    if (!perform_request(REQ_POST, "https://oa.route4me.com/api/v1/user/login", query, fields, nullptr, nullptr, true,
                         JsonResponseMode::strict_no_redirect, nullptr, ""))
        return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (!reply.isObject() || !reply["user"].isObject() || !reply["token"].isString()) {
        m_err_msg = "expected an OA login response with a user object and token string";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::authenticate_user(const Member* pMember)
{
    if (pMember == nullptr) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect param: member";
        return m_err_code;
    }

    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;

    return post_form(AUTHENTICATION_SERVICE, props, {
        {"strEmail", pMember->email.c_str()},
        {"strPassword", pMember->password1.c_str()},
        {"format", pMember->format.c_str()}
    });
}

int CRoute4Me::modify_member(Json::Value& body, ReqType method)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;

    if (!validate(props)) {
        return m_err_code;
    }
    request(method, CRoute4Me::R4_USERS, props, body);
    return m_err_code;
}

int CRoute4Me::purchase_user_license(Json::Value &body)
{
    // TODO: Implement missing functionality
    return -1;
}

int CRoute4Me::submit_user_license_purchase(const Json::Value& purchase)
{
    const char* required[] = {"member_id", "session_guid", "device_id", "device_type",
                              "subscription_name", "token", "payload", "format"};
    if (!validate(purchase, nullptr, 0, required, sizeof(required) / sizeof(required[0])))
        return m_err_code;
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    Json::Value body(purchase);
    request_json(REQ_POST, "https://api.route4me.com/api/member/user_license.php",
                 query, body, JsonResponseMode::raw);
    return m_err_code;
}

int CRoute4Me::purchase_device_license(Json::Value &body)
{
    // TODO: Implement missing functionality
    return -1;
}

int CRoute4Me::verify_device_license(const char* device_id, const char* device_type)
{
    if (!device_id || !*device_id || !device_type || !*device_type) {
        m_err_code = ERR_PARAM;
        m_err_msg = "device_id and device_type must be nonempty";
        return m_err_code;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    Json::Value body(Json::objectValue);
    body["device_id"] = device_id;
    body["device_type"] = device_type;
    body["format"] = "json";
    request_json(REQ_POST, "https://api.route4me.com/api/device/verify_device_license.php", query, body);
    return m_err_code;
}

int CRoute4Me::asset_tracking(const char *id)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["tracking"] = id;

    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::TRACKING_SERVICE, props, null);
    return m_err_code;
}

int CRoute4Me::find_asset_route_raw(const std::string& query)
{
    // The caller can pass a reference to the previous raw response or error.
    const bool missing_input = m_key.empty() || query.empty();
    Json::Value params(Json::objectValue);
    params["query"] = query;
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    m_err_msg.clear();
    if (missing_input) {
        m_err_msg = "an API key and asset route query are required";
        return m_err_code = ERR_PARAM;
    }
    params["api_key"] = m_key;
    if (!validate(params)) return m_err_code;
    Json::Value body;
    perform_request(REQ_GET, "https://api.route4me.com/api/asset/find_route.php", params, body,
                    nullptr, nullptr, false, JsonResponseMode::raw, nullptr, "");
    return m_err_code;
}

int CRoute4Me::get_device_location(const char *route_id, int start_date, int end_date,
                                   const char *period, bool last_position, const char *format)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["route_id"] = route_id;
    props["format"] = format;
    props["last_position"] = last_position;
    props["time_period"] = period;
    props["start_date"] = start_date;
    props["end_date"] = end_date;

    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::LOCATION_SERVICE, props, null);
    return m_err_code;
}

int CRoute4Me::get_device_location_history(const Json::Value& filters)
{
    return request_device_history(filters, false);
}

int CRoute4Me::get_device_location_history_raw(const Json::Value& filters)
{
    return request_device_history(filters, true);
}

int CRoute4Me::get_device_tracking_history_v5(const std::string& vehicle_id)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (m_key.empty() || vehicle_id.empty()) {
        m_err_msg = "an API key and vehicle ID are required for device GPS history";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["format"] = "json";
    query["vehicle_id"] = vehicle_id;
    if (!validate(query)) return m_err_code;
    Json::Value body;
    request_json(REQ_GET, "https://wh.route4me.com/modules/api/v5.0/gps",
                 query, body, JsonResponseMode::json_value);
    return m_err_code;
}

int CRoute4Me::export_tracking_history_v5(const Json::Value& filters)
{
    if (!validate(filters))
        return m_err_code;
    Json::Value query(filters);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isArray() || it->isObject()) {
            m_err_msg = "expect scalar tracking export filters";
            return m_err_code = ERR_PARAM_TP;
        }
        if (!it->isString())
            *it = it->asString();
    }
    Json::Value body;
    perform_request(REQ_GET, "https://wh.route4me.com/modules/api/v5.0/tracking-history/export",
                    query, body, nullptr, nullptr, false, JsonResponseMode::raw);
    return m_err_code;
}

int CRoute4Me::request_device_history(const Json::Value& filters, bool raw)
{
    if (!validate(filters))
        return m_err_code;
    if (!filters.isMember("route_id")) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect param: route_id";
        return m_err_code;
    }
    Json::Value query(filters);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        const std::string name = it.name();
        if (name == "api_key")
            continue;
        if (name == "member_id" || name == "start_date" || name == "end_date") {
            if (it->type() != Json::intValue && it->type() != Json::uintValue) {
                m_err_code = ERR_PARAM_TP;
                m_err_msg = "expect integer param: " + name;
                return m_err_code;
            }
            *it = it->asString();
        } else if (name == "route_id" || name == "time_period" || name == "format") {
            if (!it->isString()) {
                m_err_code = ERR_PARAM_TP;
                m_err_msg = "expect string param: " + name;
                return m_err_code;
            }
            const std::string value = it->asString();
            if (value.empty() || (name == "format" && value != "json" &&
                (!raw || (value != "xml" && value != "csv" && value != "txt")))) {
                m_err_code = ERR_PARAM;
                m_err_msg = "invalid device history param: " + name;
                return m_err_code;
            }
        } else if (name == "last_position") {
            if (!it->isBool()) {
                m_err_code = ERR_PARAM_TP;
                m_err_msg = "expect boolean param: last_position";
                return m_err_code;
            }
        } else {
            m_err_code = ERR_PARAM;
            m_err_msg = "unsupported device history filter: " + name;
            return m_err_code;
        }
    }
    if (!raw)
        query["format"] = "json";
    Json::Value body;
    const char* url = "https://api.route4me.com/api/track/get_device_location.php";
    if (raw)
        perform_request(REQ_GET, url, query, body, nullptr, nullptr, false, JsonResponseMode::raw);
    else
        request_json(REQ_GET, url, query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::read_user_locations(JsonResponseMode mode)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    query["api_key"] = m_key;
    Json::Value body;
    perform_request(REQ_GET, "https://api.route4me.com/api/track/view_user_locations.php", query, body,
                    nullptr, nullptr, true, mode, nullptr, mode == JsonResponseMode::strict ? nullptr : "");
    return m_err_code;
}

int CRoute4Me::get_user_locations()
{
    return read_user_locations(JsonResponseMode::strict);
}

static bool select_member_positions(const Json::Value& member, const Json::Value& route_id, Json::Value& result)
{
    if (member.isNull()) return true;
    if (!member.isObject()) return false;
    const auto& tracking = member["tracking"];
    if (tracking.isNull()) return true;

    Json::Value positions;
    auto select = [&](const Json::Value& position) {
        if (position.isNull()) return true;
        if (!position.isObject()) return false;
        const auto& id = position["route_id"];
        if (id.isNull()) return true;
        if (!id.isString()) return false;
        if (id == route_id) positions.append(position);
        return true;
    };
    if (tracking.isArray()) {
        for (const auto& position : tracking)
            if (!select(position)) return false;
    } else if (!select(tracking)) {
        return false;
    }
    if (!positions.empty()) {
        Json::Value match(Json::objectValue);
        for (auto it = member.begin(); it != member.end(); ++it) {
            const auto name = it.name();
            if (name != "tracking") match[name] = *it;
        }
        match["tracking"] = std::move(positions);
        result.append(std::move(match));
    }
    return true;
}

int CRoute4Me::get_user_locations_for_route(const char* route_id, Json::Value& matches)
{
    const Json::Value wanted(route_id ? route_id : "");
    matches = Json::Value();
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    m_err_msg.clear();
    if (wanted.asCString()[0] == '\0' || m_key.empty()) {
        m_err_msg = "expect a nonempty API key and route ID";
        return m_err_code = ERR_PARAM;
    }
    if (read_user_locations(JsonResponseMode::json_value_200) != 0) return m_err_code;

    const auto& records = m_json_resp;
    if (!records.isNull() && !records.isArray() && !records.isObject()) {
        m_err_msg = "expected an array or object of member location records, or null";
        return m_err_code = ERR_JSON;
    }
    Json::Value selected(Json::arrayValue);
    for (const auto& member : records) {
        if (!select_member_positions(member, wanted, selected)) {
            m_err_msg = "expected member location records with tracking positions";
            return m_err_code = ERR_JSON;
        }
    }
    matches = std::move(selected);
    return 0;
}

int CRoute4Me::search_user_locations(const char* search)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!search || !*search) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect nonempty user location query";
        return m_err_code;
    }
    query["api_key"] = m_key;
    query["query"] = search;
    Json::Value body;
    request_json(REQ_GET, "https://api.route4me.com/api/track/view_user_locations.php",
                 query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::calculate_distance(const std::string& start, const std::string& end)
{
    if (start.empty() || end.empty()) {
        m_err_msg = "expect nonempty start and end addresses";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["start"] = start;
    query["end"] = end;
    if (!validate(query))
        return m_err_code;
    Json::Value body;
    perform_request(REQ_GET, "https://api.route4me.com/api/distance.php", query, body,
                    nullptr, nullptr, false, JsonResponseMode::raw);
    return m_err_code;
}

int CRoute4Me::autocomplete_address(const std::string& address, bool include_address_book, bool include_orders)
{
    if (address.empty()) {
        m_err_msg = "expect nonempty address text";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["address"] = address;
    query["include_ab"] = include_address_book ? "true" : "false";
    query["include_orders"] = include_orders ? "true" : "false";
    if (!validate(query))
        return m_err_code;
    Json::Value body;
    request_json(REQ_GET, "https://api.route4me.com/autocomplete.php", query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::geocode_address(const char* address)
{
    if (!address || !*address) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect a nonempty address";
        return m_err_code;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["address"] = address;
    query["format"] = "json";
    query["detailed"] = "true";
    if (!validate(query))
        return m_err_code;
    Json::Value body;
    request_json(REQ_GET, "https://api.route4me.com/api/address.php", query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::batch_geocoding(const char *addresses, const char *format)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["addresses"] = addresses;
    props["format"] = format;

    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_POST, CRoute4Me::GEOCODER, props, null);
    return m_err_code;
}

int CRoute4Me::reverse_geocoding(const char *addresses, const char *format)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["addresses"] = addresses;
    props["format"] = format;

    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_POST, CRoute4Me::GEOCODER, props, null);
    return m_err_code;
}

int CRoute4Me::get_telematics_vendors()
{
    return search_telematics_vendors(Json::Value(Json::objectValue));
}

int CRoute4Me::get_telematics_vendor(const char* vendor_id)
{
    if (!vendor_id || !*vendor_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect param: vendor_id";
        return m_err_code;
    }
    Json::Value filters(Json::objectValue);
    filters["vendor_id"] = vendor_id;
    return search_telematics_vendors(filters);
}

int CRoute4Me::search_telematics_vendors(const Json::Value& filters)
{
    if (!validate(filters))
        return m_err_code;
    for (const char* field : {"s", "country", "size", "feature", "vendors"}) {
        if (filters.isMember(field) && !filters[field].isString()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = std::string("expect string param: ") + field;
            return m_err_code;
        }
    }
    for (const char* field : {"page", "per_page"}) {
        if (!filters.isMember(field))
            continue;
        const Json::Value& value = filters[field];
        if (value.type() != Json::intValue && value.type() != Json::uintValue) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = std::string("expect integer param: ") + field;
            return m_err_code;
        }
        if (!value.isUInt64()) {
            m_err_code = ERR_PARAM;
            m_err_msg = std::string("expect non-negative param: ") + field;
            return m_err_code;
        }
    }
    if (filters.isMember("is_integrated")) {
        const Json::Value& flag = filters["is_integrated"];
        if (!flag.isBool() && flag.type() != Json::intValue && flag.type() != Json::uintValue) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect is_integrated as bool or integer 0/1";
            return m_err_code;
        }
        if (!flag.isBool() && (!flag.isUInt64() || flag.asUInt64() > 1)) {
            m_err_code = ERR_PARAM;
            m_err_msg = "expect is_integrated as 0 or 1";
            return m_err_code;
        }
    }

    Json::Value props(filters);
    props["api_key"] = m_key;
    for (auto it = props.begin(); it != props.end(); ++it) {
        if (it->isNull() || it->isArray() || it->isObject()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect scalar query param: " + it.name();
            return m_err_code;
        }
        // Preserve wide integers and encode any exponent sign in real values.
        if (it->isNumeric())
            *it = it->asString();
    }
    Json::Value body;
    request_json(REQ_GET, TELEMATICS_VENDORS_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::compare_telematics_vendors(const char* vendor_ids)
{
    if (!vendor_ids || !*vendor_ids) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect param: vendors";
        return m_err_code;
    }
    Json::Value filters(Json::objectValue);
    filters["vendors"] = vendor_ids;
    return search_telematics_vendors(filters);
}

int CRoute4Me::deactivate_oa_user_admin(const std::string& admin_id)
{
    return deactivate_oa_directory_user("admins", admin_id);
}

int CRoute4Me::deactivate_oa_user_affiliate(const std::string& affiliate_id)
{
    return deactivate_oa_directory_user("affiliates", affiliate_id);
}

int CRoute4Me::deactivate_oa_participant(const std::string& participant_id)
{
    return deactivate_oa_directory_user("participants", participant_id);
}

int CRoute4Me::deactivate_oa_user_vendor(const std::string& vendor_id)
{
    return deactivate_oa_directory_user("vendors", vendor_id);
}

int CRoute4Me::deactivate_oa_directory_user(const char* directory, const std::string& user_id)
{
    // A subclass can pass its raw response buffer as the next ID.
    const bool missing_input = user_id.empty() || m_key.empty();
    std::string encoded_id;
    const bool encoded = !missing_input && m_curl && encode_path_segment(m_curl, user_id, encoded_id);
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    if (missing_input) {
        m_err_msg = "an API key and OA user ID are required";
        return m_err_code = ERR_PARAM;
    }
    if (!encoded) {
        m_err_msg = "cannot encode OA user ID";
        return m_err_code = ERR_CURL;
    }
    m_err_msg.clear();
    Json::Value query(Json::objectValue), body(Json::objectValue);
    query["api_key"] = m_key;
    body["is_active"] = false;
    if (!validate(query)) return m_err_code;
    std::string url("https://oa.route4me.com/api/v1/user/");
    url += directory;
    url += '/';
    url += encoded_id;
    if (!perform_request(REQ_PATCH, url.c_str(), query, body, nullptr, nullptr, true,
                         JsonResponseMode::strict, nullptr, ""))
        return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (!reply.isObject() || !reply["data"].isObject()) {
        m_err_msg = "expected an OA user response with a data object";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_oa_api_keys(const std::string& auth_token, int offset, int limit)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (offset < -1 || limit < -1) {
        m_err_msg = "expect nonnegative OA pagination or -1 to omit the field";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue);
    if (offset >= 0) query["offset"] = offset;
    if (limit >= 0) query["limit"] = limit;
    Json::Value body;
    return request_oa_api_keys(REQ_GET, auth_token, query, body);
}

int CRoute4Me::create_oa_api_key(const std::string& auth_token, const std::string& user_id)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (user_id.empty()) {
        m_err_msg = "OA user ID is required";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue), body(Json::objectValue);
    body["user_id"] = user_id;
    return request_oa_api_keys(REQ_POST, auth_token, query, body);
}

int CRoute4Me::request_oa_api_keys(ReqType method, const std::string& auth_token, Json::Value& query, Json::Value& body)
{
    if (auth_token.empty() || auth_token.find_first_of("\r\n\0", 0, 3) != std::string::npos) {
        m_err_msg = "a valid OA session token is required";
        return m_err_code = ERR_PARAM;
    }
    if (!validate(query))
        return m_err_code;
    const std::string header = "x-auth-token: " + auth_token;
    if (!perform_request(method, "https://oa.route4me.com/api/v1/api_keys", query, body, nullptr, nullptr,
                         true, JsonResponseMode::strict, nullptr, header.c_str()))
        return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (!reply.isObject() || (method == REQ_GET ? !reply["data"].isArray() : !reply["data"].isObject())) {
        m_err_msg = "unexpected OA key response";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_oa_vendors()
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props))
        return m_err_code;
    Json::Value body;
    request_json(REQ_GET, OA_VENDORS_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::get_oa_user_vendors()
{
    return request_oa_directory("vendors");
}

int CRoute4Me::get_oa_active_user_vendors()
{
    return request_oa_directory("vendors/active");
}

int CRoute4Me::get_oa_user_vendor(const std::string& vendor_id)
{
    return request_oa_directory("vendors", &vendor_id);
}

int CRoute4Me::get_oa_user_admins()
{
    return request_oa_directory("admins");
}

int CRoute4Me::get_oa_active_user_admins()
{
    return request_oa_directory("admins/active");
}

int CRoute4Me::get_oa_user_admin(const std::string& admin_id)
{
    return request_oa_directory("admins", &admin_id);
}

int CRoute4Me::get_oa_user_affiliates(Json::Int64 limit)
{
    return request_oa_directory("affiliates", nullptr, -1, limit);
}

int CRoute4Me::get_oa_active_user_affiliates()
{
    return request_oa_directory("affiliates/active");
}

int CRoute4Me::get_oa_user_affiliate(const std::string& affiliate_id)
{
    return request_oa_directory("affiliates", &affiliate_id);
}

int CRoute4Me::get_oa_plain_participants(Json::Int64 offset, Json::Int64 limit)
{
    return request_oa_directory("participants/plain", nullptr, offset, limit);
}

int CRoute4Me::get_oa_inactive_participants()
{
    return request_oa_directory("participants/non-active");
}

int CRoute4Me::get_oa_participant(const std::string& participant_id)
{
    return request_oa_directory("participants", &participant_id);
}

int CRoute4Me::request_oa_directory(const char* path, const std::string* id, Json::Int64 offset, Json::Int64 limit)
{
    // A subclass can pass m_raw_resp as the ID. Encode it before clearing the buffer.
    const bool missing_id = id && id->empty();
    std::string encoded;
    const bool encode_failed = id && !missing_id && (!m_curl || !encode_path_segment(m_curl, *id, encoded));
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (m_key.empty() || missing_id) {
        m_err_msg = "supply an API key and a nonempty ID for directory item requests";
        return m_err_code = ERR_PARAM;
    }
    if (encode_failed) {
        m_err_msg = "cannot encode OA directory item ID";
        return m_err_code = ERR_CURL;
    }
    if (offset < -1 || limit < -1) {
        m_err_msg = "directory pagination must be nonnegative or -1 to omit";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue), body;
    query["api_key"] = m_key;
    if (offset >= 0) query["offset"] = std::to_string(offset);
    if (limit >= 0) query["limit"] = std::to_string(limit);
    if (!validate(query)) return m_err_code;
    std::string url("https://oa.route4me.com/api/v1/user/");
    url += path;
    if (id) {
        url += '/';
        url += encoded;
    }
    // The directory key is in the query. Suppress verbose output for this transfer.
    if (!perform_request(REQ_GET, url.c_str(), query, body, nullptr, nullptr, true,
                         JsonResponseMode::strict, nullptr, ""))
        return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (!reply.isObject() || (id ? !reply["data"].isObject() : !reply["data"].isArray())) {
        m_err_msg = "unexpected OA directory response envelope";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::detect_oa_stops(const Json::Value& trace_data)
{
    if (!trace_data.isObject()) {
        m_err_msg = "expect a vehicle trace object";
        return m_err_code = ERR_PARAM_TP;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    Json::Value body(trace_data);
    if (!request_json(REQ_POST, "https://oa.route4me.com/api/v1/stops/detect",
                      query, body, JsonResponseMode::strict))
        return m_err_code;
    const auto& reply = m_json_resp;
    if (!reply.isObject() || !reply["stops"].isArray()) {
        m_err_msg = "expect a stop detection response with a stops array";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::download_oa_analysis_report(Json::Int64 member_id, Json::Int64 from_ts, Json::Int64 trim_ts,
                                         const std::string& format)
{
    Json::Value query(Json::objectValue);
    query["member_id"] = std::to_string(member_id);
    query["from_ts"] = std::to_string(from_ts);
    query["trim_ts"] = std::to_string(trim_ts);
    return download_oa_analysis(nullptr, format, query);
}

int CRoute4Me::download_oa_routes_comparison_report(const std::string& analyzed_route_id, const std::string& format)
{
    Json::Value query(Json::objectValue);
    return download_oa_analysis(&analyzed_route_id, format, query);
}

int CRoute4Me::download_oa_analysis(const std::string* route_id, const std::string& format, Json::Value& query)
{
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    if (!validate(query)) return m_err_code;
    if (m_key.empty() || (route_id && route_id->empty())) {
        m_err_msg = "supply an API key and, for comparisons, an analyzed route ID";
        return m_err_code = ERR_PARAM;
    }
    if (format != "csv" && format != "xls" && (route_id || format != "pdf")) {
        m_err_msg = "unsupported OA report download format";
        return m_err_code = ERR_PARAM;
    }
    std::string url("https://oa.route4me.com/api/v1/analysis/");
    if (route_id) {
        std::string encoded;
        if (!encode_path_segment(m_curl, *route_id, encoded)) {
            m_err_msg = "cannot encode analyzed route ID";
            return m_err_code = ERR_CURL;
        }
        url += "routes_comparison/" + encoded + "/";
        query["analyzed_route_id"] = *route_id;
    }
    url += "download/report";
    query["api_key"] = m_key;
    query["format"] = format;
    Json::Value body;
    perform_request(REQ_GET, url.c_str(), query, body, nullptr, nullptr, false, JsonResponseMode::report_download);
    return m_err_code;
}

int CRoute4Me::create_oa_report_settings(const Json::Value& settings)
{
    Json::Value body(settings);
    return request_oa_report_settings(REQ_POST, "", body);
}

int CRoute4Me::draw_oa_plain_participants(Json::Int64 start, Json::Int64 length, Json::Int64 draw)
{
    return post_oa_draw_page("https://oa.route4me.com/api/v1/user/participants/plain", start, length, draw);
}

int CRoute4Me::draw_oa_telematics_connections(Json::Int64 start, Json::Int64 length, Json::Int64 draw)
{
    return post_oa_draw_page("https://oa.route4me.com/api/v1/user/telematics-connections", start, length, draw);
}

int CRoute4Me::post_oa_draw_page(const char* url, Json::Int64 start, Json::Int64 length, Json::Int64 draw)
{
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    if (m_key.empty()) {
        m_err_msg = "an API key is required for an OA draw request";
        return m_err_code = ERR_PARAM;
    }
    m_err_msg.clear();
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    const std::string start_text = std::to_string(start);
    const std::string length_text = std::to_string(length);
    const std::string draw_text = std::to_string(draw);
    if (post_form(url, query, {{"start", start_text.c_str()}, {"length", length_text.c_str()},
                              {"draw", draw_text.c_str()}}, JsonResponseMode::strict, true) != 0)
        return m_err_code;

    const Json::Value& reply = m_json_resp;
    if (!reply.isObject() || !reply["data"].isArray()) {
        m_err_msg = "expected an OA draw response with a data array";
        return m_err_code = ERR_JSON;
    }
    for (std::string_view name : {"recordsTotal", "recordsFiltered", "draw"}) {
        const Json::Value* count = reply.find(name.data(), name.data() + name.size());
        if (count && count->type() != Json::intValue && count->type() != Json::uintValue) {
            m_err_msg = "expected an integer OA draw response field: " + std::string(name);
            return m_err_code = ERR_JSON;
        }
    }
    return m_err_code;
}

int CRoute4Me::get_oa_report_settings(const std::string& user_id)
{
    Json::Value body;
    return request_oa_report_settings(REQ_GET, user_id, body);
}

int CRoute4Me::delete_oa_report_settings(const std::string& user_id)
{
    Json::Value body;
    return request_oa_report_settings(REQ_DELETE, user_id, body);
}

int CRoute4Me::request_oa_report_settings(ReqType method, const std::string& user_id, Json::Value& body)
{
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    Json::Value query(Json::objectValue);
    if (!validate(query)) return m_err_code;
    if (m_key.empty()) {
        m_err_msg = "an API key is required for OA report settings";
        return m_err_code = ERR_PARAM;
    }
    query["api_key"] = m_key;
    if (method == REQ_POST) {
        const Json::Value& input = body;
        if (!input.isObject() || (input.isMember("user_id") && !input["user_id"].isString()) ||
            (input.isMember("settings") && !input["settings"].isObject())) {
            m_err_msg = "expect an object with a string user_id and object settings when supplied";
            return m_err_code = ERR_PARAM;
        }
    } else {
        if (user_id.empty()) {
            m_err_msg = "an OA user ID is required";
            return m_err_code = ERR_PARAM;
        }
        query["user_id"] = user_id;
    }
    if (!request_json(method, "https://oa.route4me.com/api/v1/report/settings/", query, body, JsonResponseMode::strict))
        return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (!reply.isObject() ||
        (method == REQ_DELETE && reply.isMember("message") && !reply["message"].isString()) ||
        (method != REQ_DELETE && reply.isMember("settings") && !reply["settings"].isObject())) {
        m_err_msg = "unexpected OA report settings response";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_oa_telematics_connections(const Json::Value& pagination)
{
    // Pagination may refer to a field in the last parsed response.
    Json::Value query(pagination);
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (!query.isObject()) {
        m_err_msg = "expect a pagination object for OA connections";
        return m_err_code = ERR_PARAM_TP;
    }
    for (auto it = query.begin(); it != query.end(); ++it) {
        const auto name = it.name();
        if (name != "offset" && name != "limit") {
            m_err_msg = "unknown OA connection pagination field";
            return m_err_code = ERR_PARAM;
        }
        if (it->type() != Json::intValue && it->type() != Json::uintValue) {
            m_err_msg = "OA connection pagination fields must be integers";
            return m_err_code = ERR_PARAM_TP;
        }
        *it = it->asString();
    }
    return read_oa_connections("https://oa.route4me.com/api/v1/user/telematics-connections", query, Json::arrayValue);
}

int CRoute4Me::get_oa_participant_telematics_connection(const std::string& participant_id,
                                                       const std::string& connection_id)
{
    // Either ID may be the subclass-visible raw response buffer.
    const bool missing_id = participant_id.empty() || connection_id.empty();
    std::string participant, connection;
    const bool encoded = !missing_id && m_curl && encode_path_segment(m_curl, participant_id, participant) &&
                         encode_path_segment(m_curl, connection_id, connection);
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (missing_id) {
        m_err_msg = "supply the OA participant and connection IDs";
        return m_err_code = ERR_PARAM;
    }
    if (!encoded) {
        m_err_msg = "cannot encode OA participant connection IDs";
        return m_err_code = ERR_CURL;
    }
    const std::string url = "https://oa.route4me.com/api/v1/user/participants/" + participant +
                            "/telematics-connection/" + connection;
    Json::Value query(Json::objectValue);
    return read_oa_connections(url, query, Json::objectValue);
}

int CRoute4Me::read_oa_connections(const std::string& url, Json::Value& query, Json::ValueType data_type)
{
    if (m_key.empty()) {
        m_err_msg = "an API key is required for OA connections";
        return m_err_code = ERR_PARAM;
    }
    m_err_msg.clear();
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    Json::Value body;
    if (!perform_request(REQ_GET, url.c_str(), query, body, nullptr, nullptr, true,
                         JsonResponseMode::strict, nullptr, ""))
        return m_err_code;
    const auto& reply = m_json_resp;
    if (!reply.isObject() || reply["data"].type() != data_type) {
        m_err_msg = "unexpected OA telematics connection response envelope";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_oa_system_algos()
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (m_key.empty()) {
        m_err_msg = "an API key is required for system algorithms";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue), body;
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    if (!request_json(REQ_GET, "https://oa.route4me.com/api/v1/algos/", query, body, JsonResponseMode::strict))
        return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (!reply.isObject() || !reply["data"].isArray()) {
        m_err_msg = "expect an OA algorithms object with a data array";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_depot_territory(Json::Int64 page)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    m_err_code = 0;
    m_err_msg.clear();
    if (m_key.empty()) {
        m_err_msg = "expect an API key";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue), body;
    query["api_key"] = m_key;
    query["page"] = std::to_string(page);
    perform_request(REQ_GET, "https://apps.route4me.com/depots/territory/api/v1.0/territory/",
                    query, body, nullptr, nullptr, false, JsonResponseMode::raw);
    return m_err_code;
}

int CRoute4Me::get_oa_route_data(const std::string& route_id)
{
    return request_oa_route_data("", route_id);
}

int CRoute4Me::get_oa_actual_route_data(const std::string& analyzed_route_id)
{
    return request_oa_route_data("actual/", analyzed_route_id);
}

int CRoute4Me::get_oa_combined_route_data(const std::string& analyzed_route_id)
{
    return request_oa_route_data("combined/", analyzed_route_id);
}

int CRoute4Me::request_oa_route_data(const char* kind, const std::string& id)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (m_key.empty() || id.empty()) {
        m_err_msg = "an API key and route or analyzed-route ID are required";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue), body;
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    std::string encoded;
    if (!encode_path_segment(m_curl, id, encoded)) {
        m_err_msg = "cannot encode OA route-data identifier";
        return m_err_code = ERR_CURL;
    }
    const std::string url = std::string("https://oa.route4me.com/api/v1/route-data-proxy/") + kind + encoded;
    if (!request_json(REQ_GET, url.c_str(), query, body, JsonResponseMode::strict)) return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (!reply.isObject() || (std::string_view(kind) == "combined/" &&
        ((reply.isMember("data") && !reply["data"].isObject()) ||
         (reply.isMember("metadata") && !reply["metadata"].isObject())))) {
        m_err_msg = "unexpected OA route-data response shape";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_oa_detected_routes(const Json::Value& member_id, const Json::Value& timestamps)
{
    return request_oa_detected_routes(member_id, "", timestamps, false);
}

int CRoute4Me::get_oa_detected_route(const Json::Value& member_id, const std::string& internal_route_id)
{
    return get_oa_detected_route(member_id, internal_route_id, Json::Value(Json::objectValue));
}

int CRoute4Me::get_oa_detected_route(const Json::Value& member_id, const std::string& internal_route_id,
                                   const Json::Value& timestamps)
{
    return request_oa_detected_routes(member_id, internal_route_id, timestamps, true);
}

int CRoute4Me::request_oa_detected_routes(const Json::Value& member_id, const std::string& internal_route_id,
                                        const Json::Value& timestamps, bool single)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (m_key.empty() || (single && internal_route_id.empty())) {
        m_err_msg = "an API key and, for an item read, an internal route ID are required";
        return m_err_code = ERR_PARAM;
    }
    if (member_id.type() != Json::intValue && member_id.type() != Json::uintValue) {
        m_err_msg = "expect an integer member ID";
        return m_err_code = ERR_PARAM_TP;
    }
    if (!timestamps.isObject()) {
        m_err_msg = "expect a timestamp options object";
        return m_err_code = ERR_PARAM_TP;
    }
    if (!single && (!timestamps.isMember("timestamp_from") || !timestamps.isMember("timestamp_to"))) {
        m_err_msg = "the detected-route list requires timestamp_from and timestamp_to";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue), body;
    for (auto it = timestamps.begin(); it != timestamps.end(); ++it) {
        const std::string name = it.name();
        if (name == "api_key") continue;
        if (name != "timestamp_from" && name != "timestamp_to") {
            m_err_msg = "unsupported detected-route query option";
            return m_err_code = ERR_PARAM;
        }
        if (it->type() != Json::intValue && it->type() != Json::uintValue) {
            m_err_msg = "detected-route timestamps must be JSON integers";
            return m_err_code = ERR_PARAM_TP;
        }
        query[name] = it->asString();
    }
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    std::string member, route;
    if (!encode_path_segment(m_curl, member_id.asString(), member) ||
        (single && !encode_path_segment(m_curl, internal_route_id, route))) {
        m_err_msg = "cannot encode detected-route path";
        return m_err_code = ERR_CURL;
    }
    const std::string url = "https://oa.route4me.com/api/v1/audit/members/" + member +
        "/detected-routes" + (single ? "/" + route : "");
    if (!request_json(REQ_GET, url.c_str(), query, body, JsonResponseMode::strict)) return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (!reply.isObject() || !reply["data"].isArray()) {
        m_err_msg = "expect a detected-route response object with a data array";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_oa_depots(const std::string& member_id, const std::string& algo_id)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (member_id.empty()) {
        m_err_msg = "a member ID is required for the OA depot list";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue);
    query["member_id"] = member_id;
    if (!algo_id.empty()) query["algo_id"] = algo_id;
    return request_oa_depots("", query);
}

int CRoute4Me::get_oa_gps_track_statistics(Json::Int64 from_ts, Json::Int64 trim_ts, const Json::Value& filters)
{
    return get_oa_grouped_statistics("gps-track/received", from_ts, trim_ts, filters);
}

int CRoute4Me::get_oa_analysis_session_statistics(Json::Int64 from_ts, Json::Int64 trim_ts, const Json::Value& filters)
{
    return get_oa_grouped_statistics("analysis-session/created", from_ts, trim_ts, filters);
}

int CRoute4Me::get_oa_depot_detection_statistics(Json::Int64 from_ts, Json::Int64 trim_ts, const Json::Value& filters)
{
    return get_oa_grouped_statistics("depot/detected", from_ts, trim_ts, filters, {"group_field", "distinct"});
}

int CRoute4Me::get_oa_route_creation_statistics(Json::Int64 from_ts, Json::Int64 trim_ts, const Json::Value& filters)
{
    return get_oa_grouped_statistics("route/created", from_ts, trim_ts, filters, {"algorithm_type"});
}

int CRoute4Me::get_oa_route_destination_statistics(Json::Int64 from_ts, Json::Int64 trim_ts, const Json::Value& filters)
{
    return get_oa_grouped_statistics("route-destination/created", from_ts, trim_ts, filters);
}

int CRoute4Me::get_oa_stop_detection_statistics(Json::Int64 from_ts, Json::Int64 trim_ts, const Json::Value& filters)
{
    return get_oa_grouped_statistics("stop/detected", from_ts, trim_ts, filters);
}

int CRoute4Me::get_oa_telematics_connection_statistics(Json::Int64 from_ts, Json::Int64 trim_ts, const Json::Value& filters)
{
    return get_oa_grouped_statistics("telematic-connection/created", from_ts, trim_ts, filters);
}

int CRoute4Me::get_oa_grouped_statistics(const char* resource, Json::Int64 from_ts, Json::Int64 trim_ts,
                                         const Json::Value& filters, std::initializer_list<const char*> extra_fields)
{
    Json::Value query(filters);
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    if (!validate(query)) return m_err_code;
    if (m_key.empty()) {
        m_err_msg = "an API key is required for OA statistics";
        return m_err_code = ERR_PARAM;
    }
    for (auto it = query.begin(); it != query.end(); ++it) {
        const auto name = it.name();
        if (name != "group_period" && name != "filter_name" && name != "filter_value" &&
            std::find(extra_fields.begin(), extra_fields.end(), name) == extra_fields.end()) {
            m_err_msg = "unknown filter for this OA statistics resource";
            return m_err_code = ERR_PARAM;
        }
        if (!it->isString()) {
            m_err_msg = "OA statistics filters must be strings";
            return m_err_code = ERR_PARAM_TP;
        }
    }
    query["api_key"] = m_key;
    query["from_ts"] = std::to_string(from_ts);
    query["trim_ts"] = std::to_string(trim_ts);
    const std::string url = std::string("https://oa.route4me.com/api/v1/statistics/") + resource + "/count-grouped";
    std::string request_url;
    if (!make_arg(m_curl, url.c_str(), query, request_url, true)) {
        m_err_msg = "cannot encode OA statistics filters";
        return m_err_code = ERR_CURL;
    }
    Json::Value body, no_query(Json::objectValue);
    if (!request_json(REQ_GET, request_url.c_str(), no_query, body, JsonResponseMode::strict)) return m_err_code;
    const auto& reply = m_json_resp;
    if (!reply.isObject() || !reply["data"].isArray()) {
        m_err_msg = "expected grouped OA statistics with a data array";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_oa_depot(const std::string& depot_id)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    if (depot_id.empty()) {
        m_err_msg = "a depot ID is required";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue);
    return request_oa_depots(depot_id, query);
}

int CRoute4Me::request_oa_depots(const std::string& depot_id, Json::Value& query)
{
    if (m_key.empty()) {
        m_err_msg = "an API key is required for OA depots";
        return m_err_code = ERR_PARAM;
    }
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    std::string url("https://oa.route4me.com/api/v1/depot/");
    if (!depot_id.empty()) {
        std::string encoded;
        if (!encode_path_segment(m_curl, depot_id, encoded)) {
            m_err_msg = "cannot encode OA depot ID";
            return m_err_code = ERR_CURL;
        }
        url += encoded;
    }
    Json::Value body;
    if (!request_json(REQ_GET, url.c_str(), query, body, JsonResponseMode::strict)) return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (!reply.isObject() || (depot_id.empty() ? !reply["data"].isArray() : !reply["data"].isObject())) {
        m_err_msg = "unexpected OA depot response envelope";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_oa_user_member_devices(const Json::Value& filters)
{
    return request_oa_device_read(OADeviceRead::all_devices, "", filters);
}

int CRoute4Me::get_oa_member_devices(Json::Int64 member_id, const Json::Value& filters)
{
    return request_oa_device_read(OADeviceRead::member_devices, std::to_string(member_id), filters);
}

int CRoute4Me::get_oa_member_device(const std::string& device_id, const Json::Value& filters)
{
    return request_oa_device_read(OADeviceRead::device, device_id, filters);
}

int CRoute4Me::get_oa_member_device_track(const std::string& device_id)
{
    return request_oa_device_read(OADeviceRead::track, device_id, Json::Value(Json::objectValue));
}

int CRoute4Me::get_oa_member_device_stop(const std::string& device_id, const std::string& stop_timestamp)
{
    return request_oa_device_read(OADeviceRead::stop, device_id, Json::Value(Json::objectValue), stop_timestamp);
}

int CRoute4Me::request_oa_device_read(OADeviceRead operation, std::string identifier, const Json::Value& filters,
                                      std::string stop_timestamp)
{
    // Inputs can refer to the previous parsed reply or the protected raw buffer.
    Json::Value query(filters);
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    m_err_code = 0;
    m_err_msg.clear();
    if (m_key.empty() || (operation != OADeviceRead::all_devices && identifier.empty())) {
        m_err_msg = "supply an API key and a nonempty member or device ID";
        return m_err_code = ERR_PARAM;
    }
    if (operation == OADeviceRead::stop && stop_timestamp.empty()) {
        m_err_msg = "supply a nonempty OA device stop timestamp";
        return m_err_code = ERR_PARAM;
    }
    if (!query.isObject()) {
        m_err_msg = "expect an OA device filter object";
        return m_err_code = ERR_PARAM_TP;
    }
    const bool collection = operation == OADeviceRead::all_devices || operation == OADeviceRead::member_devices;
    for (auto it = query.begin(); it != query.end(); ++it) {
        const std::string name = it.name();
        const bool search = collection && name == "search";
        const bool integer = name == "offset" || (collection && name == "limit") ||
            name == "created_time_from_ts" || name == "created_time_trim_ts" ||
            name == "last_moved_at_from_ts" || name == "last_moved_at_trim_ts" ||
            name == "last_position_received_from_ts" || name == "last_position_received_trim_ts" ||
            (operation == OADeviceRead::all_devices && name == "member_id");
        if (!search && !integer) {
            m_err_msg = "unknown filter for this OA device read";
            return m_err_code = ERR_PARAM;
        }
        if (search ? !it->isString() : (it->type() != Json::intValue && it->type() != Json::uintValue)) {
            m_err_msg = "OA device search must be a string and numeric filters must be integers";
            return m_err_code = ERR_PARAM_TP;
        }
        if (integer)
            *it = it->type() == Json::uintValue ? std::to_string(it->asUInt64()) : std::to_string(it->asInt64());
    }
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    std::string url("https://oa.route4me.com/api/v1/user/members");
    if (operation == OADeviceRead::all_devices) {
        url += "/devices";
    } else {
        std::string encoded;
        if (!encode_path_segment(m_curl, identifier, encoded)) {
            m_err_msg = "cannot encode OA member or device ID";
            return m_err_code = ERR_CURL;
        }
        if (operation == OADeviceRead::member_devices) {
            url += "/" + encoded + "/devices";
        } else {
            url += "/devices/" + encoded;
            if (operation == OADeviceRead::track)
                url += "/track";
            if (operation == OADeviceRead::stop) {
                if (!encode_path_segment(m_curl, stop_timestamp, encoded)) {
                    m_err_msg = "cannot encode OA device stop timestamp";
                    return m_err_code = ERR_CURL;
                }
                url += "/stops/" + encoded;
            }
        }
    }
    Json::Value body;
    if (!perform_request(REQ_GET, url.c_str(), query, body, nullptr, nullptr,
                         true, JsonResponseMode::strict, nullptr, ""))
        return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (operation == OADeviceRead::stop && reply.isObject() && reply["error"].isString()) {
        m_err_msg = "OA device stop lookup returned an error";
        return m_err_code = ERR_API;
    }
    const bool valid = operation == OADeviceRead::track ? reply.isArray() :
        reply.isObject() && (operation == OADeviceRead::stop ? reply["data"].isObject() : reply["data"].isArray());
    if (!valid) {
        m_err_msg = "unexpected OA member-device response shape";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

template <class T> void CRoute4Me::append_url(std::string& url, T arg) const
{
    std::stringstream ss;
    ss << arg;
    url += ss.str() + "/";
}

int CRoute4Me::get_oa_analysis_monitoring(Json::Int64 start, Json::Int64 length, Json::Int64 ts_from, Json::Int64 ts_to)
{
    Json::Value query(Json::objectValue);
    query["start"] = std::to_string(start);
    query["length"] = std::to_string(length);
    query["ts_from"] = std::to_string(ts_from);
    query["ts_to"] = std::to_string(ts_to);
    return request_oa_analysis_read("monitoring", nullptr, query, Json::Value(Json::objectValue), false);
}

int CRoute4Me::get_oa_analysis_report(const std::string& report_id, const Json::Value& options)
{
    Json::Value query(Json::objectValue);
    return request_oa_analysis_read("report", &report_id, query, options, false);
}

int CRoute4Me::get_oa_member_analysis_summary(Json::Int64 member_id, const Json::Value& options)
{
    Json::Value query(Json::objectValue);
    query["member_id"] = std::to_string(member_id);
    return request_oa_analysis_read("summary", nullptr, query, options, true);
}

int CRoute4Me::get_oa_original_route_analysis_summary(const std::string& original_route_id, const Json::Value& options)
{
    Json::Value query(Json::objectValue);
    return request_oa_analysis_read("summary", &original_route_id, query, options, true);
}

int CRoute4Me::get_oa_analyzed_route_summary(const std::string& analyzed_route_id, const Json::Value& options)
{
    Json::Value query(Json::objectValue);
    return request_oa_analysis_read("route", &analyzed_route_id, query, options, false);
}

int CRoute4Me::add_oa_analysis_options(Json::Value& query, const Json::Value& options, bool allow_time_range)
{
    if (!validate(options)) return m_err_code;
    for (auto it = options.begin(); it != options.end(); ++it) {
        const auto name = it.name();
        const bool flag = name == "show_savings" || name == "show_business_summary" ||
                          name == "show_location_analysis_summary" || name == "show_location_analysis" ||
                          name == "show_detailed_routes_analysis";
        if (!flag && !(allow_time_range && (name == "from_ts" || name == "trim_ts"))) {
            m_err_msg = "unknown analysis option";
            return m_err_code = ERR_PARAM;
        }
        if (it->type() != Json::intValue && it->type() != Json::uintValue) {
            m_err_msg = "analysis options must be integers";
            return m_err_code = ERR_PARAM_TP;
        }
        query[name] = it->asString();
    }
    return m_err_code;
}

int CRoute4Me::request_oa_analysis_read(const char* path, const std::string* id, Json::Value& query,
                                        const Json::Value& options, bool allow_time_range)
{
    const int option_result = add_oa_analysis_options(query, options, allow_time_range);
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    if (option_result) return option_result;
    if (m_key.empty() || (id && id->empty())) {
        m_err_msg = "supply an API key and a nonempty ID for item reads";
        return m_err_code = ERR_PARAM;
    }
    std::string url = std::string("https://oa.route4me.com/api/v1/analysis/") + path;
    if (id) {
        std::string encoded;
        if (!encode_path_segment(m_curl, *id, encoded)) {
            m_err_msg = "cannot encode analysis item ID";
            return m_err_code = ERR_CURL;
        }
        url += "/" + encoded;
    }
    query["api_key"] = m_key;
    Json::Value body;
    if (!request_json(REQ_GET, url.c_str(), query, body, JsonResponseMode::strict)) return m_err_code;
    const auto& reply = m_json_resp;
    if (!reply.isObject()) {
        m_err_msg = "expected an OA analysis response object";
        return m_err_code = ERR_JSON;
    }
    if (reply["error"].isString() && reply["code"].isString()) {
        m_err_msg = "OA analysis request returned an error";
        return m_err_code = ERR_API;
    }
    return m_err_code;
}

int CRoute4Me::get_street_address(int seqno)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props)) {
        return m_err_code;
    }

    std::string url = std::string(CRoute4Me::STREET_SERVICE );
    append_url(url, seqno);
    Json::Value null;
    request(CRoute4Me::REQ_GET, url.c_str(), props, null);
    return m_err_code;
}

int CRoute4Me::get_street_address(const AddressData& addr, int offset, int limit)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props)) {
        return m_err_code;
    }

    std::string zipCode, houseNumber;
    if (!encode_url_component(m_curl, addr.zipCode, zipCode) ||
        !encode_url_component(m_curl, addr.houseNumber, houseNumber)) {
        m_err_code = ERR_CURL;
        m_err_msg = "cannot encode street address URL";
        return m_err_code;
    }

    std::string url = std::string(CRoute4Me::STREET_SERVICE) +
                                  ((addr.houseNumber.empty()) ? "zipcode/" : "service/");
    url += zipCode + "/";
    if (!addr.houseNumber.empty()) {
        url += houseNumber + "/";
    }
    if (offset >= 0) {
        append_url(url, offset);
        append_url(url, limit);
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, url.c_str(), props, null);
    return m_err_code;
}

int CRoute4Me::get_all_streets(int limit, int offset)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props)) {
        return m_err_code;
    }

    std::string url = std::string(CRoute4Me::STREET_SERVICE );

    if (offset >= 0) {
       append_url(url, offset);
       append_url(url, limit);
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, url.c_str(), props, null);
    return m_err_code;
}

int CRoute4Me::create_oa_participant(const Json::Value& fields)
{
    return write_oa_directory_user("participants", nullptr, fields);
}

int CRoute4Me::register_oa_participant(const Json::Value& fields)
{
    return write_oa_directory_user("participants/register", nullptr, fields);
}

int CRoute4Me::update_oa_participant(const std::string& participant_id, const Json::Value& fields)
{
    return write_oa_directory_user("participants", &participant_id, fields);
}

int CRoute4Me::create_oa_user_vendor(const Json::Value& fields)
{
    return write_oa_directory_user("vendors", nullptr, fields);
}

int CRoute4Me::update_oa_user_vendor(const std::string& vendor_id, const Json::Value& fields)
{
    return write_oa_directory_user("vendors", &vendor_id, fields);
}

int CRoute4Me::create_oa_user_admin(const Json::Value& fields)
{
    return write_oa_directory_user("admins", nullptr, fields);
}

int CRoute4Me::update_oa_user_admin(const std::string& admin_id, const Json::Value& fields)
{
    return write_oa_directory_user("admins", &admin_id, fields);
}

int CRoute4Me::update_oa_user_affiliate(const std::string& affiliate_id, const Json::Value& fields)
{
    return write_oa_directory_user("affiliates", &affiliate_id, fields);
}

int CRoute4Me::write_oa_directory_user(const char* directory, const std::string* id, Json::Value fields)
{
    // An update can reuse the prior response for both its ID and its fields.
    const bool missing_input = m_key.empty() || (id && id->empty());
    std::string encoded_id;
    const bool encode_failed = id && !missing_input && (!m_curl || !encode_path_segment(m_curl, *id, encoded_id));
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    if (missing_input) {
        m_err_msg = "supply an API key and a nonempty OA user ID for updates";
        return m_err_code = ERR_PARAM;
    }
    if (!fields.isObject()) {
        m_err_msg = "OA account fields must be a JSON object";
        return m_err_code = ERR_PARAM_TP;
    }
    if (encode_failed) {
        m_err_msg = "cannot encode OA user ID";
        return m_err_code = ERR_CURL;
    }
    std::string url("https://oa.route4me.com/api/v1/user/");
    url += directory;
    if (id) {
        url += '/';
        url += encoded_id;
    }
    return send_oa_account_write(id ? REQ_PUT : REQ_POST, url, fields);
}

int CRoute4Me::send_oa_account_write(ReqType method, const std::string& url, Json::Value& fields)
{
    m_err_msg.clear();
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query)) return m_err_code;
    if (!perform_request(method, url.c_str(), query, fields, nullptr, nullptr, true,
                         JsonResponseMode::strict_no_redirect, nullptr, ""))
        return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (method == REQ_DELETE && reply.isObject() && reply["error"].isString()) {
        m_err_msg = "OA connection deletion returned an error";
        return m_err_code = ERR_API;
    }
    if (!reply.isObject() || !reply.isMember("data") ||
        reply["data"].type() != (method == REQ_DELETE ? Json::nullValue : Json::objectValue)) {
        m_err_msg = method == REQ_DELETE ? "expected an OA deletion response with null data" :
                                          "expected an OA account response with a data object";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_subusers()
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;

    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::USER_SERVICE, props, null);
    return m_err_code;
}

int CRoute4Me::write_user_v4(ReqType method, const Json::Value& member)
{
    if (!member.isObject()) {
        m_err_msg = "expect a member object";
        return m_err_code = ERR_PARAM_TP;
    }
    if (method != REQ_POST) {
        const auto& id = member["member_id"];
        if (!((id.isString() && !id.asString().empty()) ||
              (id.type() == Json::intValue && id.asInt64() > 0) ||
              (id.type() == Json::uintValue && id.asUInt64() > 0))) {
            m_err_msg = "expect a member_id string or positive integer";
            return m_err_code = ERR_PARAM;
        }
    }
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    query["api_key"] = m_key;
    Json::Value body(member);
    if (!request_json(method, "https://api.route4me.com/api.v4/user.php", query, body, JsonResponseMode::strict))
        return m_err_code;
    if (method == REQ_DELETE) {
        const Json::Value& result = m_json_resp;
        if (!result.isObject() || !result["status"].isBool()) {
            m_err_msg = "expect boolean status in member deletion response";
            return m_err_code = ERR_JSON;
        }
        if (!result["status"].asBool()) {
            m_err_msg = "member deletion failed";
            return m_err_code = ERR_API;
        }
    }
    return m_err_code;
}

int CRoute4Me::create_user_v4(const Json::Value& member)
{
    return write_user_v4(REQ_POST, member);
}

int CRoute4Me::update_user_v4(const Json::Value& member)
{
    return write_user_v4(REQ_PUT, member);
}

int CRoute4Me::delete_user_v4(const Json::Value& member_id)
{
    Json::Value member(Json::objectValue);
    member["member_id"] = member_id;
    return write_user_v4(REQ_DELETE, member);
}

int CRoute4Me::validate_session(const char *session_id, const char *member_id, const char *format)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["session_guid"] = session_id;
    props["member_id"] = member_id;
    props["format"] = format;

    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::VALIDATE_SESSION, props, null);
    return m_err_code;

}

int CRoute4Me::expire_member_session(const std::string& session_guid, const std::string& user_id)
{
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    Json::Value query(Json::objectValue);
    if (!validate(query)) return m_err_code;
    if (session_guid.empty() || user_id.empty() || m_key.empty()) {
        m_err_msg = "an API key, session GUID and user ID are required";
        return m_err_code = ERR_PARAM;
    }
    query["api_key"] = m_key;
    query["session_guid"] = session_guid;
    query["user_id"] = user_id;
    query["format"] = "json";
    Json::Value body;
    // The session credential is in the query. Suppress tracing without adding a header.
    perform_request(REQ_GET, "https://api.route4me.com/datafeed/session/expire_session.php",
                    query, body, nullptr, nullptr, true, JsonResponseMode::json_value, nullptr, "");
    return m_err_code;
}

int CRoute4Me::get_config(const char *key)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (key)
    {
        props["config_key"] = key;
    }

    if (!validate(props)) {
        return m_err_code;
    }

    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::CONFIG_SERVICE, props, null);
    return m_err_code;
}

int CRoute4Me::modify_config(Json::Value &value, ReqType method)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;

    if (!validate(props)) {
        return m_err_code;
    }

    request(method, CRoute4Me::CONFIG_SERVICE, props, value);
    return m_err_code;
}

int CRoute4Me::get_vehicles_by_state(const char* state, const char* search_query)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!state || (std::string_view(state) != "active" && std::string_view(state) != "all" &&
                   std::string_view(state) != "pending" && std::string_view(state) != "deleted")) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect vehicle state active, all, pending or deleted";
        return m_err_code;
    }
    query["api_key"] = m_key;
    query["show"] = state;
    if (search_query && *search_query)
        query["search_query"] = search_query;
    Json::Value body;
    request_json(REQ_GET, vehicles_v5, query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::request_vehicle_v5(ReqType method, const char* vehicle_id, const Json::Value& data)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if ((method == REQ_POST || method == REQ_PATCH) && !data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect vehicle data as a JSON object";
        return m_err_code;
    }
    std::string url(vehicles_v5);
    if (method != REQ_POST) {
        if (!vehicle_id || !*vehicle_id) {
            m_err_code = ERR_PARAM;
            m_err_msg = "expect nonempty vehicle ID";
            return m_err_code;
        }
        std::string encoded;
        if (!encode_path_segment(m_curl, vehicle_id, encoded)) {
            m_err_code = ERR_CURL;
            m_err_msg = "cannot encode vehicle ID";
            return m_err_code;
        }
        url += "/" + encoded;
    }
    query["api_key"] = m_key;
    Json::Value body(data);
    request_json(method, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::create_vehicle_v5(const Json::Value& data)
{
    return request_vehicle_v5(REQ_POST, nullptr, data);
}

int CRoute4Me::get_vehicle_v5(const char* vehicle_id)
{
    return request_vehicle_v5(REQ_GET, vehicle_id, Json::Value());
}

int CRoute4Me::update_vehicle_v5(const char* vehicle_id, const Json::Value& data)
{
    return request_vehicle_v5(REQ_PATCH, vehicle_id, data);
}

int CRoute4Me::delete_vehicle_v5(const char* vehicle_id)
{
    return request_vehicle_v5(REQ_DELETE, vehicle_id, Json::Value());
}

int CRoute4Me::get_vehicles_paginated_v5()
{
    return get_vehicles_paginated_v5(Json::Value(Json::objectValue));
}

int CRoute4Me::get_vehicles_paginated_v5(const Json::Value& options)
{
    if (!validate(options))
        return m_err_code;
    Json::Value query(Json::objectValue);
    for (auto it = options.begin(); it != options.end(); ++it) {
        const std::string name = it.name();
        if (name == "api_key")
            continue;
        if (name == "order_by") {
            if (!it->isArray()) {
                m_err_code = ERR_PARAM_TP;
                m_err_msg = "expect order_by as an array of string pairs";
                return m_err_code;
            }
            for (Json::ArrayIndex i = 0; i < it->size(); ++i) {
                const auto& pair = (*it)[i];
                if (!pair.isArray() || pair.size() != 2 || !pair[0].isString() ||
                    pair[0].asString().empty() || !pair[1].isString() ||
                    (pair[1] != "asc" && pair[1] != "desc" && pair[1] != " ")) {
                    m_err_code = ERR_PARAM;
                    m_err_msg = "expect order_by pairs of field and asc/desc direction";
                    return m_err_code;
                }
                const std::string prefix = "order_by[" + std::to_string(i) + "]";
                query[prefix + "[0]"] = pair[0];
                query[prefix + "[1]"] = pair[1];
            }
            continue;
        }
        if (it->isNull() || it->isObject() || it->isArray() ||
            ((name == "page" || name == "per_page") && !it->isNumeric()) ||
            ((name == "show" || name == "search_query") && !it->isString())) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "invalid vehicle page query type: " + name;
            return m_err_code;
        }
        if (name == "show" && *it != "active" && *it != "all" && *it != "pending" && *it != "deleted") {
            m_err_code = ERR_PARAM;
            m_err_msg = "expect vehicle state active, all, pending or deleted";
            return m_err_code;
        }
        if (query.isMember(name)) {
            m_err_code = ERR_PARAM;
            m_err_msg = "conflicting vehicle page query field: " + name;
            return m_err_code;
        }
        query[name] = it->isNumeric() ? Json::Value(it->asString()) : *it;
    }
    query["api_key"] = m_key;
    const std::string url = std::string(vehicles_v5) + "/paginate";
    Json::Value body;
    request_json(REQ_GET, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_vehicle_profile_by_license_plate(const char* license_plate)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!license_plate || !*license_plate) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect nonempty vehicle license plate";
        return m_err_code;
    }
    query["api_key"] = m_key;
    query["vehicle_license_plate"] = license_plate;
    Json::Value body;
    const std::string url = std::string(vehicles_v5) + "/license";
    request_json(REQ_GET, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_vehicle_track_v5(const char* vehicle_id)
{
    return get_vehicle_track_v5(vehicle_id, Json::Value(Json::objectValue));
}

int CRoute4Me::get_vehicle_track_v5(const char* vehicle_id, const Json::Value& options)
{
    if (!validate(options))
        return m_err_code;
    if (!vehicle_id || !*vehicle_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect nonempty vehicle ID";
        return m_err_code;
    }
    Json::Value query(options);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isArray() || it->isObject() ||
            ((it.name() == "start" || it.name() == "end") && !it->isString())) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect string track dates and non-null scalar query options";
            return m_err_code;
        }
        if (it->isNumeric())
            *it = it->asString();
    }
    std::string encoded;
    if (!encode_path_segment(m_curl, vehicle_id, encoded)) {
        m_err_code = ERR_CURL;
        m_err_msg = "cannot encode vehicle ID";
        return m_err_code;
    }
    const std::string url = std::string(vehicles_v5) + "/" + encoded + "/track";
    Json::Value body;
    request_json(REQ_GET, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::get_latest_vehicle_locations_v5(const std::vector<std::string>& vehicle_ids)
{
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    m_err_msg.clear();
    Json::Value query(Json::objectValue);
    if (!validate(query)) return m_err_code;
    if (m_key.empty()) {
        m_err_msg = "an API key is required for vehicle locations";
        return m_err_code = ERR_PARAM;
    }
    std::string encoded;
    if (!encode_url_component(m_curl, m_key, encoded)) {
        m_err_msg = "cannot encode vehicle locations API key";
        return m_err_code = ERR_CURL;
    }
    // Build the repeated ids[] parameters in order; a JSON object cannot retain duplicate keys.
    std::string url = std::string(vehicles_v5) + "/location?api_key=" + encoded;
    for (const std::string& id : vehicle_ids) {
        if (id.empty()) {
            m_err_msg = "expect a nonempty vehicle ID";
            return m_err_code = ERR_PARAM;
        }
        if (!encode_url_component(m_curl, id, encoded)) {
            m_err_msg = "cannot encode vehicle ID";
            return m_err_code = ERR_CURL;
        }
        url += "&ids%5B%5D=";
        url += encoded;
    }
    Json::Value body;
    if (!perform_request(REQ_GET, url.c_str(), query, body, nullptr, nullptr, true,
                         JsonResponseMode::strict, nullptr, ""))
        return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (!reply.isObject() || !reply["data"].isArray()) {
        m_err_msg = "expected a vehicle locations response with a data array";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::search_vehicles_v5(const Json::Value& data)
{
    if (!validate(data))
        return m_err_code;
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    Json::Value body(data);
    const std::string url = std::string(vehicles_v5) + "/search";
    request_json(REQ_POST, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::assign_vehicle_v5(const Json::Value& data)
{
    if (!validate(data))
        return m_err_code;
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    Json::Value body(data);
    const std::string url = std::string(vehicles_v5) + "/assign";
    request_json(REQ_POST, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::execute_vehicle_order_v5(const Json::Value& data)
{
    if (!validate(data))
        return m_err_code;
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    Json::Value body(data);
    const std::string url = std::string(vehicles_v5) + "/execute";
    request_json(REQ_POST, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::request_vehicle_lifecycle(const char* action, const Json::Value& vehicle_ids)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!vehicle_ids.isArray()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect vehicle IDs as a JSON array";
        return m_err_code;
    }
    if (vehicle_ids.empty()) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect at least one vehicle ID";
        return m_err_code;
    }
    for (Json::ArrayIndex i = 0; i < vehicle_ids.size(); ++i) {
        if (!vehicle_ids[i].isString() || vehicle_ids[i].asString().empty()) {
            m_err_code = ERR_PARAM;
            m_err_msg = "expect nonempty string vehicle IDs";
            return m_err_code;
        }
        query["vehicle_ids[" + std::to_string(i) + "]"] = vehicle_ids[i];
    }
    query["api_key"] = m_key;
    const std::string url = std::string(vehicles_v5) + "/bulk/" + action;
    Json::Value body;
    request_json(REQ_POST, url.c_str(), query, body, JsonResponseMode::job);
    return m_err_code;
}

int CRoute4Me::bulk_activate_vehicles(const Json::Value& vehicle_ids)
{
    return request_vehicle_lifecycle("activate", vehicle_ids);
}

int CRoute4Me::bulk_deactivate_vehicles(const Json::Value& vehicle_ids)
{
    return request_vehicle_lifecycle("deactivate", vehicle_ids);
}

int CRoute4Me::bulk_restore_vehicles(const Json::Value& vehicle_ids)
{
    return request_vehicle_lifecycle("restore", vehicle_ids);
}

int CRoute4Me::bulk_delete_vehicles(const Json::Value& vehicle_ids)
{
    return request_vehicle_lifecycle("delete", vehicle_ids);
}

int CRoute4Me::bulk_update_vehicles(const Json::Value& vehicles)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!vehicles.isArray()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect vehicles as a JSON array";
        return m_err_code;
    }
    if (vehicles.empty()) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect at least one vehicle";
        return m_err_code;
    }
    for (const auto& vehicle : vehicles) {
        if (!vehicle.isObject() || !vehicle["vehicle_id"].isString() || vehicle["vehicle_id"].asString().empty()) {
            m_err_code = ERR_PARAM;
            m_err_msg = "expect vehicle objects with nonempty string vehicle_id";
            return m_err_code;
        }
    }
    query["api_key"] = m_key;
    Json::Value body(Json::objectValue);
    body["vehicles"] = vehicles;
    const std::string url = std::string(vehicles_v5) + "/bulk/update";
    request_json(REQ_POST, url.c_str(), query, body, JsonResponseMode::job);
    return m_err_code;
}

int CRoute4Me::request_vehicle_job(const char* kind, const char* job_id)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!job_id || !*job_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect nonempty vehicle job ID";
        return m_err_code;
    }
    std::string encoded;
    if (!encode_path_segment(m_curl, job_id, encoded)) {
        m_err_code = ERR_CURL;
        m_err_msg = "cannot encode vehicle job ID";
        return m_err_code;
    }
    query["api_key"] = m_key;
    const std::string url = std::string(vehicles_v5) + "/job-tracker/" + kind + "/" + encoded;
    Json::Value body;
    request_json(REQ_GET, url.c_str(), query, body, JsonResponseMode::job);
    return m_err_code;
}

int CRoute4Me::get_vehicle_job_status(const char* job_id)
{
    return request_vehicle_job("status", job_id);
}

int CRoute4Me::get_vehicle_job_result(const char* job_id)
{
    return request_vehicle_job("result", job_id);
}

int CRoute4Me::get_vehicles_paginated_legacy(const Json::Value& options)
{
    // The caller may pass pagination settings from this client's previous response.
    Json::Value query(options);
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    if (!validate(query))
        return m_err_code;
    if (m_key.empty()) {
        m_err_msg = "supply an API key for legacy vehicle pagination";
        return m_err_code = ERR_PARAM;
    }
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it.name() != "page" && it.name() != "perPage") {
            m_err_msg = "expected page or perPage for legacy vehicle pagination";
            return m_err_code = ERR_PARAM;
        }
        if (it->type() != Json::intValue && it->type() != Json::uintValue) {
            m_err_msg = "legacy vehicle pagination fields must be integers";
            return m_err_code = ERR_PARAM_TP;
        }
        *it = it->asString();
    }
    query["api_key"] = m_key;
    query["with_pagination"] = "true";
    Json::Value body;
    if (!request_json(REQ_GET, "https://wh.route4me.com/modules/api/vehicles", query, body, JsonResponseMode::strict_200))
        return m_err_code;
    if (!m_json_resp.isObject() || (m_json_resp.isMember("data") &&
        !m_json_resp["data"].isNull() && !m_json_resp["data"].isArray())) {
        m_err_msg = "expected a legacy vehicle page object with vehicle rows";
        return m_err_code = ERR_API;
    }
    return m_err_code;
}

int CRoute4Me::get_vehicles(int offset, int limit)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["offset"] = offset;
    props["limit"] = limit;

    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::VEHICLES_SERVICE, props, null);
    return m_err_code;
}

int CRoute4Me::register_telematics_member(Json::Int64 member_id)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["member_id"] = Json::Value(member_id).asString();
    if (!validate(props))
        return m_err_code;
    Json::Value body;
    request_json(REQ_GET, TELEMATICS_REGISTER_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::register_telematics_vendor_account(Json::Int64 member_id, bool is_virtual)
{
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    Json::Value query(Json::objectValue);
    if (!validate(query)) return m_err_code;
    if (m_key.empty()) {
        m_err_msg = "a Route4Me API key is required for vendor registration";
        return m_err_code = ERR_PARAM;
    }
    query["api_key"] = m_key;
    query["member_id"] = std::to_string(member_id);
    query["is_virtual"] = is_virtual ? "true" : "false";
    Json::Value body;
    if (!request_json(REQ_GET, "https://production-api-telematics.route4me.com/api", query, body,
                      JsonResponseMode::strict)) return m_err_code;
    const auto& reply = m_json_resp;
    if (!reply.isObject() || !reply["api_token"].isString()) {
        m_err_msg = "expected a telematics vendor account response with an API token";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::request_telematics_connection(ReqType method, const char* api_token,
                                            const char* connection_token, const Json::Value& data,
                                            bool single_connection)
{
    Json::Value props(Json::objectValue);
    if (!validate(props))
        return m_err_code;
    if (!api_token || !*api_token || (single_connection && (!connection_token || !*connection_token))) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect nonempty telematics token parameters";
        return m_err_code;
    }
    if ((method == REQ_POST || method == REQ_PUT) && !data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect telematics connection data as a JSON object";
        return m_err_code;
    }
    props["api_token"] = api_token;
    if (single_connection)
        props["connection_token"] = connection_token;
    Json::Value body(data);
    request_json(method, TELEMATICS_CONNECTIONS_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::get_telematics_connections(const char* api_token)
{
    return request_telematics_connection(REQ_GET, api_token, nullptr, Json::Value(), false);
}

int CRoute4Me::get_telematics_connections_v5(Json::Int64 page, int per_page, const char* connection_token)
{
    if (m_key.empty() || page < 1 || per_page < 1 || per_page > 100 ||
        (connection_token && !*connection_token)) {
        m_raw_resp.clear();
        m_json_resp = Json::Value();
        m_err_msg = "supply an API key, a positive page, 1 to 100 records per page and a nonempty token if filtering";
        return m_err_code = ERR_PARAM;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["page"] = std::to_string(page);
    query["per_page"] = per_page;
    if (connection_token) query["connection_token"] = connection_token;
    m_err_msg.clear();
    if (!validate(query)) return m_err_code;

    Json::Value body;
    if (!perform_request(REQ_GET, "https://wh.route4me.com/modules/api/v5.0/telematics/connections",
                         query, body, nullptr, nullptr, true, JsonResponseMode::strict_200, nullptr, ""))
        return m_err_code;
    if (!m_json_resp.isArray()) {
        m_err_msg = "expected an array of telematics connections";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_telematics_errors(const char* api_token, int page, int limit)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!api_token || !*api_token || page < 1 || limit < 1) {
        m_err_msg = "expect a telematics token, positive page and positive limit";
        return m_err_code = ERR_PARAM;
    }
    query["api_token"] = api_token;
    query["page"] = page;
    query["limit"] = limit;
    Json::Value body;
    if (!request_json(REQ_GET, "https://production-api-telematics.route4me.com/api/errors",
                      query, body, JsonResponseMode::strict))
        return m_err_code;
    const auto& result = m_json_resp;
    if (!result.isObject() || !result["data"].isArray()) {
        m_err_msg = "expect a telematics errors page with a data array";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::request_telematics_info(VehicleInfoRead operation, const char* api_token, const char* vehicle_id)
{
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    Json::Value query(Json::objectValue);
    if (!validate(query)) return m_err_code;
    if (!api_token || !*api_token || (operation != VehicleInfoRead::list && (!vehicle_id || !*vehicle_id))) {
        m_err_msg = "expect a telematics token and a vehicle ID for item reads";
        return m_err_code = ERR_PARAM;
    }
    query["api_token"] = api_token;
    std::string url = "https://production-api-telematics.route4me.com/api/info/";
    if (operation == VehicleInfoRead::list) {
        url += "vehicles";
    } else {
        std::string id;
        if (!encode_path_segment(m_curl, vehicle_id, id)) {
            m_err_msg = "cannot encode telematics vehicle ID";
            return m_err_code = ERR_CURL;
        }
        url += "vehicle/" + id;
        if (operation == VehicleInfoRead::track)
            url += "/track";
    }
    Json::Value body;
    if (!request_json(REQ_GET, url.c_str(), query, body, JsonResponseMode::strict))
        return m_err_code;
    if (operation == VehicleInfoRead::vehicle ? !m_json_resp.isObject() : !m_json_resp.isArray()) {
        m_err_msg = "unexpected telematics vehicle information response shape";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_telematics_info_vehicles(const char* api_token)
{
    return request_telematics_info(VehicleInfoRead::list, api_token, nullptr);
}

int CRoute4Me::get_telematics_info_vehicle(const char* api_token, const char* vehicle_id)
{
    return request_telematics_info(VehicleInfoRead::vehicle, api_token, vehicle_id);
}

int CRoute4Me::get_telematics_info_vehicle_track(const char* api_token, const char* vehicle_id)
{
    return request_telematics_info(VehicleInfoRead::track, api_token, vehicle_id);
}

int CRoute4Me::get_telematics_gateway_connections(const char* api_token)
{
    Json::Value props(Json::objectValue);
    if (!validate(props))
        return m_err_code;
    if (!api_token || !*api_token) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect nonempty telematics API token";
        return m_err_code;
    }
    props["api_token"] = api_token;
    Json::Value body;
    request_json(REQ_GET, TELEMATICS_GATEWAY_CONNECTIONS_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::get_telematics_gateway_connection(const char* api_token, const char* connection_token)
{
    // Both tokens may point into the previous response.
    Json::Value query(Json::objectValue);
    if (api_token && *api_token) query["api_token"] = api_token;
    const std::string connection = connection_token ? connection_token : "";
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    m_err_msg.clear();
    if (!validate(query)) return m_err_code;
    if (query.empty() || connection.empty() || connection == "." || connection == "..") {
        m_err_msg = "expected a telematics API token and a valid connection token";
        return m_err_code = ERR_PARAM;
    }
    std::string encoded;
    if (!encode_path_segment(m_curl, connection, encoded)) {
        m_err_msg = "cannot encode telematics connection token";
        return m_err_code = ERR_CURL;
    }
    const std::string url = std::string(TELEMATICS_GATEWAY_CONNECTIONS_HOST) + "/" + encoded;
    Json::Value body;
    if (perform_request(REQ_GET, url.c_str(), query, body, nullptr, nullptr, true,
                        JsonResponseMode::json_value, nullptr, "")) {
        if (m_json_resp.isNull() || m_json_resp.isObject()) return m_err_code;
        m_err_msg = "expected a telematics gateway connection object or null";
        m_err_code = ERR_JSON;
    }
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    return m_err_code;
}

int CRoute4Me::get_telematics_connection(const char* api_token, const char* connection_token)
{
    return request_telematics_connection(REQ_GET, api_token, connection_token, Json::Value(), true);
}

int CRoute4Me::request_telematics_gateway_vehicles(const char* api_token,
                                                  const char* connection_token, const char* suffix)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    Json::Value props(Json::objectValue);
    if (!validate(props)) return m_err_code;
    if (!api_token || !*api_token || !connection_token || !*connection_token) {
        m_err_msg = "expect nonempty telematics API and connection tokens";
        return m_err_code = ERR_PARAM;
    }
    std::string encoded;
    if (!encode_path_segment(m_curl, connection_token, encoded)) {
        m_err_msg = "cannot encode telematics connection token";
        return m_err_code = ERR_CURL;
    }
    const std::string url = std::string(TELEMATICS_GATEWAY_CONNECTIONS_HOST) + "/" + encoded + "/vehicles" + suffix;
    props["api_token"] = api_token;
    Json::Value body;
    if (!request_json(REQ_GET, url.c_str(), props, body, JsonResponseMode::strict)) return m_err_code;
    const Json::Value& reply = m_json_resp;
    if (std::string_view(suffix) == "/resync") {
        if (!reply.isObject() || !reply["status"].isString()) {
            m_err_msg = "expect a telematics resync status string";
            return m_err_code = ERR_JSON;
        }
        if (reply["status"].asString() != "OK") {
            m_err_msg = "telematics resync was not acknowledged";
            return m_err_code = ERR_API;
        }
    } else if (!reply.isArray()) {
        m_err_msg = "expect a telematics vehicle array";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_telematics_connection_vehicles(const char* api_token, const char* connection_token)
{
    return request_telematics_gateway_vehicles(api_token, connection_token, "");
}

int CRoute4Me::get_telematics_vehicle_locations(const char* api_token, const char* connection_token)
{
    return request_telematics_gateway_vehicles(api_token, connection_token, "/locations");
}

int CRoute4Me::resync_telematics_vehicles(const char* api_token, const char* connection_token)
{
    return request_telematics_gateway_vehicles(api_token, connection_token, "/resync");
}

int CRoute4Me::create_oa_participant_telematics_connection(const std::string& participant_id,
                                                          const Json::Value& fields)
{
    return write_oa_participant_connection(REQ_POST, participant_id, nullptr, fields);
}

int CRoute4Me::rename_oa_participant_telematics_connection(const std::string& participant_id,
                                                          const std::string& connection_id, const std::string& name)
{
    Json::Value fields(Json::objectValue);
    fields["name"] = name;
    return write_oa_participant_connection(REQ_PUT, participant_id, &connection_id, std::move(fields));
}

int CRoute4Me::delete_oa_participant_telematics_connection(const std::string& participant_id,
                                                          const std::string& connection_id)
{
    return write_oa_participant_connection(REQ_DELETE, participant_id, &connection_id, Json::Value());
}

int CRoute4Me::write_oa_participant_connection(ReqType method, const std::string& participant_id,
                                               const std::string* connection_id, Json::Value fields)
{
    // IDs may refer to the previous raw response. Fields are already owned by this call.
    const bool missing_input = m_key.empty() || participant_id.empty() || (connection_id && connection_id->empty());
    std::string participant, connection;
    const bool valid_fields = method == REQ_DELETE || fields.isObject();
    const bool encoded = !missing_input && valid_fields && m_curl &&
                         encode_path_segment(m_curl, participant_id, participant) &&
                         (!connection_id || encode_path_segment(m_curl, *connection_id, connection));
    m_raw_resp.clear();
    m_json_resp = Json::Value();
    if (missing_input) {
        m_err_msg = "supply an API key, a participant ID and, for item requests, a connection ID";
        return m_err_code = ERR_PARAM;
    }
    if (!valid_fields) {
        m_err_msg = "OA connection fields must be a JSON object";
        return m_err_code = ERR_PARAM_TP;
    }
    if (!encoded) {
        m_err_msg = "cannot encode OA participant or connection ID";
        return m_err_code = ERR_CURL;
    }
    std::string url = "https://oa.route4me.com/api/v1/user/participants/" + participant + "/telematics-connection";
    if (connection_id) {
        url += '/';
        url += connection;
    }
    return send_oa_account_write(method, url, fields);
}

int CRoute4Me::create_telematics_connection(const char* api_token, const Json::Value& data)
{
    return request_telematics_connection(REQ_POST, api_token, nullptr, data, false);
}

int CRoute4Me::update_telematics_connection(const char* api_token, const char* connection_token,
                                          const Json::Value& data)
{
    return request_telematics_connection(REQ_PUT, api_token, connection_token, data, true);
}

int CRoute4Me::delete_telematics_connection(const char* api_token, const char* connection_token)
{
    return request_telematics_connection(REQ_DELETE, api_token, connection_token, Json::Value(), true);
}

int CRoute4Me::get_telematics_vendors_info(const char* api_token)
{
    Json::Value props(Json::objectValue);
    if (!validate(props))
        return m_err_code;
    if (!api_token || !*api_token) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect nonempty telematics API token";
        return m_err_code;
    }
    props["api_token"] = api_token;
    Json::Value body;
    request_json(REQ_GET, TELEMATICS_VENDORS_INFO_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::sync_pending_telematics_data(const Json::Value& data)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props))
        return m_err_code;
    if (!data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect telematics sync data as a JSON object";
        return m_err_code;
    }
    Json::Value body(data);
    request_json(REQ_POST, R5_TELEMATICS_SYNC_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::create_vehicle_profile(const Json::Value& data)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props))
        return m_err_code;
    if (!data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect vehicle profile data as a JSON object";
        return m_err_code;
    }

    Json::Value body(data);
    request_json(REQ_POST, R5_VEHICLE_PROFILES_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::get_vehicle_profiles()
{
    return get_vehicle_profiles(Json::Value(Json::objectValue));
}

int CRoute4Me::get_vehicle_profiles(const Json::Value& filters)
{
    if (!validate(filters))
        return m_err_code;

    Json::Value props(filters);
    props["api_key"] = m_key;
    for (auto it = props.begin(); it != props.end(); ++it) {
        if (it->isNull() || it->isArray() || it->isObject()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect scalar query param: " + it.name();
            return m_err_code;
        }
        // Preserve full-width integers and encode '+' in scientific notation
        // through the shared serializer's string path, using only this copy.
        if (it->isNumeric())
            *it = it->asString();
    }
    Json::Value body;
    request_json(REQ_GET, R5_VEHICLE_PROFILES_HOST, props, body);
    return m_err_code;
}

int CRoute4Me::request_vehicle_profile(ReqType method, const char* profile_id, const Json::Value& data)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props))
        return m_err_code;
    if (!profile_id || !*profile_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect param: profile_id";
        return m_err_code;
    }
    if (method == REQ_PATCH && !data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect vehicle profile data as a JSON object";
        return m_err_code;
    }

    std::string encoded_id;
    if (!encode_url_component(m_curl, profile_id, encoded_id)) {
        m_err_code = ERR_CURL;
        m_err_msg = "cannot encode vehicle profile URL";
        return m_err_code;
    }
    if (encoded_id == ".")
        encoded_id = "%2E";
    else if (encoded_id == "..")
        encoded_id = "%2E%2E";
    const std::string url = std::string(R5_VEHICLE_PROFILES_HOST) + "/" + encoded_id;
    Json::Value body(data);
    request_json(method, url.c_str(), props, body);
    return m_err_code;
}

int CRoute4Me::get_vehicle_profile(const char* profile_id)
{
    return request_vehicle_profile(REQ_GET, profile_id, Json::Value());
}

int CRoute4Me::delete_vehicle_profile(const char* profile_id)
{
    return request_vehicle_profile(REQ_DELETE, profile_id, Json::Value());
}

int CRoute4Me::update_vehicle_profile(const char* profile_id, const Json::Value& data)
{
    return request_vehicle_profile(REQ_PATCH, profile_id, data);
}

int CRoute4Me::get_vehicle_capacity_profiles()
{
    return get_vehicle_capacity_profiles(Json::Value(Json::objectValue));
}

int CRoute4Me::get_vehicle_capacity_profiles(const Json::Value& options)
{
    if (!validate(options))
        return m_err_code;
    Json::Value query(options);
    query["api_key"] = m_key;
    for (auto it = query.begin(); it != query.end(); ++it) {
        if (it->isNull() || it->isArray() || it->isObject()) {
            m_err_code = ERR_PARAM_TP;
            m_err_msg = "expect scalar capacity profile query param: " + it.name();
            return m_err_code;
        }
        if (it->isNumeric() || it->isBool())
            *it = it->asString();
    }
    Json::Value body;
    request_json(REQ_GET, R5_VEHICLE_CAPACITY_PROFILES_HOST, query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::request_vehicle_capacity_profile(ReqType method, const char* profile_id, const Json::Value& data)
{
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (!validate(query))
        return m_err_code;
    if ((method == REQ_POST || method == REQ_PATCH) && !data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect capacity profile data as a JSON object";
        return m_err_code;
    }
    std::string url(R5_VEHICLE_CAPACITY_PROFILES_HOST);
    if (method != REQ_POST) {
        if (!profile_id || !*profile_id) {
            m_err_code = ERR_PARAM;
            m_err_msg = "expect nonempty capacity profile ID";
            return m_err_code;
        }
        std::string encoded;
        if (!encode_path_segment(m_curl, profile_id, encoded)) {
            m_err_code = ERR_CURL;
            m_err_msg = "cannot encode capacity profile URL";
            return m_err_code;
        }
        url += "/" + encoded;
    }
    Json::Value body(data);
    request_json(method, url.c_str(), query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::create_vehicle_capacity_profile(const Json::Value& data)
{
    return request_vehicle_capacity_profile(REQ_POST, nullptr, data);
}

int CRoute4Me::get_vehicle_capacity_profile(const char* profile_id)
{
    return request_vehicle_capacity_profile(REQ_GET, profile_id, Json::Value());
}

int CRoute4Me::delete_vehicle_capacity_profile(const char* profile_id)
{
    return request_vehicle_capacity_profile(REQ_DELETE, profile_id, Json::Value());
}

int CRoute4Me::update_vehicle_capacity_profile(const char* profile_id, const Json::Value& data)
{
    return request_vehicle_capacity_profile(REQ_PATCH, profile_id, data);
}

int CRoute4Me::preview_file(const char *id, const char *format)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["strUploadID"] = id;
    props["format"] = format;

    if (!validate(props)) {
        return m_err_code;
    }
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::PREVIEW_SERVICE, props, null);
    return m_err_code;
}

int CRoute4Me::upload_file(const char *file_name, const char *format)
{
    if (!file_name || !*file_name || !format) {
        m_err_code = ERR_PARAM;
        m_err_msg = "expect a file path and response format";
        return m_err_code;
    }
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["format"] = format;

    return post_form(UPLOAD_SERVICE, props, {{"strFilename", file_name, FormValue::file}});
}

int CRoute4Me::upload_geocoding_addresses(const Json::Value& rows)
{
    if (!rows.isArray()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect an array of address rows";
        return m_err_code;
    }
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    if (!validate(props))
        return m_err_code;
    Json::Value body(Json::objectValue);
    body["rows"] = rows;
    request_json(REQ_POST, "https://www.route4me.com/actions/upload/json-geocode.php", props, body);
    return m_err_code;
}

int CRoute4Me::save_geocoded_addresses(const char* optimization_problem_id)
{
    Json::Value query(Json::objectValue);
    if (!validate(query))
        return m_err_code;
    if (!optimization_problem_id || !*optimization_problem_id) {
        m_err_msg = "expect a nonempty temporary optimization problem ID";
        return m_err_code = ERR_PARAM;
    }
    query["api_key"] = m_key;
    Json::Value body(Json::objectValue);
    body["optimization_problem_id"] = optimization_problem_id;
    if (!request_json(REQ_POST, "https://api.route4me.com/api/address_book/save_geocoded.php",
                      query, body, JsonResponseMode::strict))
        return m_err_code;
    if (!m_json_resp.isObject() || !m_json_resp.isMember("status") || !m_json_resp["status"].isBool()) {
        m_err_msg = "expect boolean status in save-geocoded response";
        return m_err_code = ERR_JSON;
    }
    if (!m_json_resp["status"].asBool()) {
        m_err_msg = "saving geocoded addresses failed";
        return m_err_code = ERR_API;
    }
    return m_err_code;
}

int CRoute4Me::upload_geocoding(const char *id)
{
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["strUploadID"] = id;

    if (!validate(props)) {
        return m_err_code;
    }

    Json::Value null;
    request(CRoute4Me::REQ_POST, CRoute4Me::UPLOAD_GEOCODING, props, null);
    return m_err_code;
}

///////////////////////////////////////////////////////////////////////////////
// CURL wrapper

void CRoute4Me::init()
{
    curl_global_init(CURL_GLOBAL_ALL);
}

void CRoute4Me::cleanup()
{
    curl_global_cleanup();
}

// make full URL from api entry point and parameters
static bool make_arg(CURL *curl, const char *url, const Json::Value& props, std::string& ret, bool include_empty_strings)
{
    ret = url;
    bool first = true;
    if(props.isObject())
    {
        for (auto it = props.begin(); it != props.end(); ++it)
        {
            std::string val;
            const Json::Value& v = *it;
            switch(v.type())
            {
            case Json::intValue:
                val = Json::valueToString(v.asLargestInt());
                break;
            case Json::uintValue:
                val = Json::valueToString(v.asLargestUInt());
                break;
            case Json::realValue:
                val = Json::valueToString(v.asDouble());
                break;
            case Json::stringValue: {
                const char *begin = nullptr, *end = nullptr;
                if (v.getString(&begin, &end) &&
                    !encode_url_component(curl, std::string_view(begin, end - begin), val))
                    return false;
                break;
            }
            case Json::booleanValue:
                val = v.asBool() ? "1" : "0";
                break;
            default:
                val = "";
            }
            if (!val.empty() || (include_empty_strings && v.isString()))
            {
                const char *end = nullptr;
                const char *name = it.memberName(&end);
                ret += first ? '?' : '&';
                if (!append_query_name(curl, std::string_view(name, end - name), ret))
                    return false;
                ret += '=';
                ret += val;
                first = false;
            }
        }
    }
    return true;
}

// callback for libcurl to read response
static size_t read_http_resp(char *contents, size_t size, size_t nmemb, void *userp)
{
    auto& body = *static_cast<std::string*>(userp);
    if (size == 0 || nmemb == 0 || nmemb > (body.max_size() - body.size()) / size)
        return 0;
    const size_t bytes = size * nmemb;
    try {
        body.append(contents, bytes);
    } catch (const std::bad_alloc&) {
        return 0;
    }
    return bytes;
}

namespace {
using CurlString = std::unique_ptr<char, decltype(&curl_free)>;

struct JobHeaders {
    std::string id;
    std::string location;
    std::optional<std::string> running_time;
};

size_t read_receipt_headers(char* contents, size_t size, size_t count, void* context)
{
    if (size == 0 || count > std::numeric_limits<size_t>::max() / size)
        return 0;
    if (std::string_view(contents, size * count).starts_with("HTTP/"))
        static_cast<std::string*>(context)->clear();
    return read_http_resp(contents, size, count, context);
}

size_t read_job_headers(char* contents, size_t size, size_t count, void* context)
{
    if (size == 0 || count > std::numeric_limits<size_t>::max() / size)
        return 0;
    const size_t bytes = size * count;
    auto& headers = *static_cast<JobHeaders*>(context);
    const std::string_view line(contents, bytes);
    try {
        // Interim HTTP responses must not supply metadata for the final response.
        if (line.starts_with("HTTP/")) {
            headers.id.clear();
            headers.location.clear();
            if (headers.running_time)
                headers.running_time->clear();
        } else {
            const auto colon = line.find(':');
            if (colon != std::string_view::npos) {
                std::string_view value = line.substr(colon + 1);
                const auto first = value.find_first_not_of(" \t");
                value = first == std::string_view::npos ? std::string_view() : value.substr(first);
                const auto last = value.find_last_not_of(" \t\r\n");
                value = last == std::string_view::npos ? std::string_view() : value.substr(0, last + 1);
                if (colon == 8 && curl_strnequal(contents, "x-job-id", 8))
                    headers.id = value;
                else if (colon == 8 && curl_strnequal(contents, "location", 8))
                    headers.location = value;
                else if (headers.running_time && colon == sizeof("x-r4m-async-job-running-time") - 1 &&
                         curl_strnequal(contents, "x-r4m-async-job-running-time", colon))
                    *headers.running_time = value;
            }
        }
    } catch (const std::bad_alloc&) {
        return 0;
    }
    return bytes;
}

CurlString url_part(const CURLU *url, CURLUPart part, unsigned flags = 0)
{
    char *value = nullptr;
    if (curl_url_get(url, part, &value, flags) != CURLUE_OK)
        return {nullptr, curl_free};
    return {value, curl_free};
}

bool same_https_origin(const char *original, const char *target)
{
    using Url = std::unique_ptr<CURLU, decltype(&curl_url_cleanup)>;
    Url from(curl_url(), curl_url_cleanup);
    Url to(curl_url(), curl_url_cleanup);
    if (!from || !to ||
        curl_url_set(from.get(), CURLUPART_URL, original, CURLU_DISALLOW_USER) != CURLUE_OK ||
        curl_url_set(to.get(), CURLUPART_URL, target, CURLU_DISALLOW_USER) != CURLUE_OK)
        return false;

    auto from_scheme = url_part(from.get(), CURLUPART_SCHEME);
    auto to_scheme = url_part(to.get(), CURLUPART_SCHEME);
    auto from_host = url_part(from.get(), CURLUPART_HOST);
    auto to_host = url_part(to.get(), CURLUPART_HOST);
    auto from_port = url_part(from.get(), CURLUPART_PORT, CURLU_DEFAULT_PORT);
    auto to_port = url_part(to.get(), CURLUPART_PORT, CURLU_DEFAULT_PORT);
    // Scoped IPv6 addresses identify a network interface in addition to a host.
    char *zone = nullptr;
    CURLUcode from_zone = curl_url_get(from.get(), CURLUPART_ZONEID, &zone, 0);
    curl_free(zone);
    zone = nullptr;
    CURLUcode to_zone = curl_url_get(to.get(), CURLUPART_ZONEID, &zone, 0);
    curl_free(zone);
    return from_scheme && to_scheme && curl_strequal(from_scheme.get(), "https") &&
           curl_strequal(to_scheme.get(), "https") && from_host && to_host &&
           curl_strequal(from_host.get(), to_host.get()) && from_port && to_port &&
           std::strcmp(from_port.get(), to_port.get()) == 0 &&
           from_zone == CURLUE_NO_ZONEID && to_zone == CURLUE_NO_ZONEID;
}
} // namespace

static CURLcode add_mime_part(curl_mime* form, const char* name, const char* value, size_t size, bool file)
{
    curl_mimepart* part = curl_mime_addpart(form);
    if (!part) return CURLE_OUT_OF_MEMORY;
    const CURLcode named = curl_mime_name(part, name);
    if (named != CURLE_OK) return named;
    if (!value) return CURLE_BAD_FUNCTION_ARGUMENT;
    return file ? curl_mime_filedata(part, value) : curl_mime_data(part, value, size);
}

int CRoute4Me::create_depot_territory(const std::string& vendors, const std::string* stores)
{
    auto fail = [&](int code, const char* message) {
        m_raw_resp.clear();
        m_json_resp = Json::Value();
        m_err_msg = message;
        return m_err_code = code;
    };
    if (m_key.empty() || vendors.find_first_not_of(" \t\r\n\v\f") == std::string::npos)
        return fail(ERR_PARAM, "an API key and depot territory vendors are required");
    if (!m_curl) return fail(ERR_CURL, "cannot init curl lib");
    std::unique_ptr<curl_mime, decltype(&curl_mime_free)> form(curl_mime_init(m_curl), curl_mime_free);
    if (!form) return fail(ERR_CURL, "cannot allocate depot territory form");
    CURLcode result = add_mime_part(form.get(), "vendors", vendors.data(), vendors.size(), false);
    if (result == CURLE_OK && stores)
        result = add_mime_part(form.get(), "stores", stores->data(), stores->size(), false);
    if (result != CURLE_OK) return fail(ERR_CURL, curl_easy_strerror(result));

    Json::Value query(Json::objectValue), body;
    query["api_key"] = m_key;
    m_err_code = 0;
    m_err_msg.clear();
    perform_request(REQ_POST, "https://route4me.com/depot.php/territory/api/v1.0/territory/",
                    query, body, form.get(), nullptr, false, JsonResponseMode::raw_receipt, nullptr, "");
    return m_err_code;
}

int CRoute4Me::create_depot_simulation(const std::string& depots_file, const std::string& locations_file,
                                      const Json::Value& fields)
{
    auto fail = [&](int code, const char* message) {
        m_raw_resp.clear();
        m_json_resp = Json::Value();
        m_err_msg = message;
        return m_err_code = code;
    };
    if (m_key.empty() || depots_file.empty() || locations_file.empty() ||
        depots_file.find('\0') != std::string::npos || locations_file.find('\0') != std::string::npos)
        return fail(ERR_PARAM, "supply an API key and two nonempty CSV file paths without null bytes");
    if (!fields.isObject()) return fail(ERR_PARAM, "supply a simulation fields object");
    if (!m_curl) return fail(ERR_CURL, "cannot init curl lib");

    // A caller can reuse the preceding response for paths or fields. libcurl copies them before transfer.
    std::unique_ptr<curl_mime, decltype(&curl_mime_free)> form(curl_mime_init(m_curl), curl_mime_free);
    if (!form) return fail(ERR_CURL, "cannot allocate depot simulation form");
    CURLcode result = add_mime_part(form.get(), "simulation.api_key", m_key.data(), m_key.size(), false);
    if (result == CURLE_OK)
        result = add_mime_part(form.get(), "simulation.depots", depots_file.c_str(), depots_file.size(), true);
    if (result == CURLE_OK)
        result = add_mime_part(form.get(), "simulation.locations", locations_file.c_str(), locations_file.size(), true);

    static constexpr std::initializer_list<std::string_view> text_fields = {
        "fuel", "miles", "work_days", "cost_per_vehicle_per_hour", "cost_per_driver_per_hour",
        "labor_peak_season", "hours", "drivers", "avg_time", "peak_season_start", "peak_season_stop",
        "vehicle_cost_per_time_period", "departure_day", "departure_time", "name"
    };
    for (auto it = fields.begin(); result == CURLE_OK && it != fields.end(); ++it) {
        const auto name = it.name();
        if (std::find(text_fields.begin(), text_fields.end(), name) == text_fields.end())
            return fail(ERR_PARAM, "unknown depot simulation field");
        if (!it->isString()) return fail(ERR_PARAM_TP, "depot simulation field values must be strings");
        const char* begin = nullptr;
        const char* end = nullptr;
        const bool has_data = it->getString(&begin, &end);
        const std::string wire_name = "simulation." + name;
        result = add_mime_part(form.get(), wire_name.c_str(), has_data ? begin : "",
                               has_data ? static_cast<size_t>(end - begin) : 0, false);
    }
    if (result != CURLE_OK) return fail(ERR_CURL, curl_easy_strerror(result));

    m_err_code = 0;
    m_err_msg.clear();
    Json::Value query(Json::objectValue), body;
    perform_request(REQ_POST, "https://apps.route4me.com/depots/api/v0.1/optimization/", query, body,
                    form.get(), nullptr, true, JsonResponseMode::json_value, nullptr, "");
    return m_err_code;
}

int CRoute4Me::upload_team_file(const std::string& file_path)
{
    return post_team_file(file_path, nullptr);
}

int CRoute4Me::upload_team_file(const std::string& file_path, const std::string& tags)
{
    return post_team_file(file_path, &tags);
}

int CRoute4Me::post_team_file(const std::string& file_path, const std::string* tags)
{
    auto fail = [&](int code, const char* message) {
        m_raw_resp.clear();
        m_json_resp = Json::Value();
        m_err_msg = message;
        return m_err_code = code;
    };
    if (m_key.empty() || file_path.empty() || file_path.find('\0') != std::string::npos)
        return fail(ERR_PARAM, "supply an API key and a nonempty file path without null bytes");
    if (!m_curl) return fail(ERR_CURL, "cannot init curl lib");
    std::unique_ptr<curl_mime, decltype(&curl_mime_free)> form(curl_mime_init(m_curl), curl_mime_free);
    if (!form) return fail(ERR_CURL, "cannot allocate team upload form");

    // libcurl copies the path and tags before the previous response or error is cleared.
    CURLcode result = add_mime_part(form.get(), "upload_file", file_path.c_str(), file_path.size(), true);
    if (result == CURLE_OK && tags)
        result = add_mime_part(form.get(), "tags", tags->data(), tags->size(), false);
    if (result != CURLE_OK) return fail(ERR_CURL, curl_easy_strerror(result));

    Json::Value query(Json::objectValue), body;
    query["api_key"] = m_key;
    m_err_code = 0;
    m_err_msg.clear();
    if (!perform_request(REQ_POST, "https://wh.route4me.com/modules/api/v5.0/team/files", query, body,
                         form.get(), nullptr, true, JsonResponseMode::json_value, nullptr, ""))
        return m_err_code;
    if (!m_json_resp.isString() && !m_json_resp.isObject()) {
        m_err_msg = "expected a team file upload response with a JSON string or object";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::update_simulation_depot(const std::string& depot_id, const Json::Value& fields)
{
    return put_depot_form("depot", depot_id, fields,
                          {"name", "cost_per_driver_per_hour", "cost_per_vehicle_per_hour", "onetime_fee", "recurring_fee"}, "name");
}

int CRoute4Me::update_depot_simulation_job(const std::string& job_id, const Json::Value& fields)
{
    return put_depot_form("job", job_id, fields, {"fuel_cost_per_gallon", "annual_inflation", "miles_per_gallon"});
}

int CRoute4Me::put_depot_form(const char* resource, const std::string& id, const Json::Value& fields,
                             std::initializer_list<const char*> allowed_fields, const char* required_field)
{
    // Values may refer to our previous parsed response. Stage the fields before clearing it.
    auto fail = [&](int code, const char* message) {
        m_raw_resp.clear();
        m_json_resp = Json::Value();
        m_err_msg = message;
        return m_err_code = code;
    };
    Json::Value query(Json::objectValue), body;
    if (!validate(query)) return m_err_code;
    if (id.empty() || m_key.empty() || !fields.isObject())
        return fail(ERR_PARAM, "supply an API key, depot or job ID and form fields");
    if (required_field && !fields.isMember(required_field))
        return fail(ERR_PARAM, "the depot update requires a name");
    std::string encoded;
    if (!encode_path_segment(m_curl, id, encoded)) return fail(ERR_CURL, "cannot encode depot service ID");
    const std::string url = std::string("https://apps.route4me.com/depots/api/v0.1/") + resource + "/" + encoded;
    std::unique_ptr<curl_mime, decltype(&curl_mime_free)> form(curl_mime_init(m_curl), curl_mime_free);
    if (!form) return fail(ERR_CURL, "cannot allocate depot service form");
    CURLcode result = add_mime_part(form.get(), "api_key", m_key.data(), m_key.size(), false);
    for (auto it = fields.begin(); it != fields.end() && result == CURLE_OK; ++it) {
        const auto name = it.name();
        if (std::find(allowed_fields.begin(), allowed_fields.end(), name) == allowed_fields.end())
            return fail(ERR_PARAM, "unknown field for this depot service update");
        if (!it->isString())
            return fail(ERR_PARAM_TP, "depot service form values must be strings");
        const char* begin = nullptr;
        const char* end = nullptr;
        const bool has_data = it->getString(&begin, &end);
        result = add_mime_part(form.get(), name.c_str(), has_data ? begin : "",
                               has_data ? static_cast<size_t>(end - begin) : 0, false);
    }
    if (result != CURLE_OK) return fail(ERR_CURL, curl_easy_strerror(result));
    perform_request(REQ_PUT, url.c_str(), query, body, form.get(), nullptr, false,
                    JsonResponseMode::raw, nullptr, "");
    return m_err_code;
}

int CRoute4Me::update_account_geofence_settings(const std::string& type, const std::string& size,
                                               const std::string& time_on_site)
{
    auto fail = [&](int code, const char* message) {
        m_raw_resp.clear();
        m_json_resp = Json::Value();
        m_err_msg = message;
        return m_err_code = code;
    };
    if (m_key.empty()) return fail(ERR_PARAM, "an API key is required for account geofence settings");
    if (!m_curl) return fail(ERR_CURL, "cannot init curl lib");
    std::unique_ptr<curl_mime, decltype(&curl_mime_free)> form(curl_mime_init(m_curl), curl_mime_free);
    if (!form) return fail(ERR_CURL, "cannot allocate geofence settings form");

    // A field may borrow the prior response or error. Stage all three before clearing it.
    const std::pair<const char*, const std::string*> fields[] = {
        {"geofence_type", &type}, {"geofence_size", &size}, {"geofence_time_on_site", &time_on_site}
    };
    for (const auto& [name, value] : fields) {
        const CURLcode result = add_mime_part(form.get(), name, value->data(), value->size(), false);
        if (result != CURLE_OK) return fail(ERR_CURL, curl_easy_strerror(result));
    }
    Json::Value query(Json::objectValue), body;
    query["api_key"] = m_key;
    m_err_code = 0;
    m_err_msg.clear();
    perform_request(REQ_POST, "https://api.route4me.com/actions/myAccount_settings_action.php", query, body,
                    form.get(), nullptr, false, JsonResponseMode::raw, nullptr, "");
    return m_err_code;
}

int CRoute4Me::post_form(const char *url, Json::Value& props, std::initializer_list<FormField> fields)
{
    return post_form(url, props, fields, JsonResponseMode::normal);
}

int CRoute4Me::post_form(const char *url, Json::Value& props, std::initializer_list<FormField> fields,
                        JsonResponseMode mode)
{
    return post_form(url, props, fields, mode, false);
}

int CRoute4Me::post_form(const char *url, Json::Value& props, std::initializer_list<FormField> fields,
                        JsonResponseMode mode, bool suppress_verbose)
{
    if (!validate(props))
        return m_err_code;
    if (mode != JsonResponseMode::normal) {
        m_raw_resp.clear();
        m_json_resp = Json::Value();
    }

    std::unique_ptr<curl_mime, decltype(&curl_mime_free)> form(curl_mime_init(m_curl), curl_mime_free);
    CURLcode result = form ? CURLE_OK : CURLE_OUT_OF_MEMORY;
    for (const FormField& field : fields) {
        if (result != CURLE_OK)
            break;
        result = add_mime_part(form.get(), field.name, field.value, CURL_ZERO_TERMINATED, field.kind == FormValue::file);
    }
    if (result != CURLE_OK) {
        m_err_msg = curl_easy_strerror(result);
        m_err_code = ERR_CURL;
        return m_err_code;
    }

    Json::Value null;
    perform_request(REQ_POST, url, props, null, form.get(), nullptr, mode != JsonResponseMode::normal,
                    mode, nullptr, suppress_verbose ? "" : nullptr);
    return m_err_code;
}

bool CRoute4Me::request(ReqType method, const char *url, Json::Value& props, Json::Value& content)
{
    return request_with_optimization_addresses(method, url, props, content, nullptr);
}

bool CRoute4Me::request_with_optimization_addresses(ReqType method, const char* url, Json::Value& props,
                                                  Json::Value& content, const Json::Value* addresses)
{
    // A form staged by a subclass belongs to its next POST only.
    std::unique_ptr<curl_httppost, decltype(&free_legacy_form)> legacy_form(
        method == REQ_POST ? std::exchange(formpost, nullptr) : nullptr, free_legacy_form);
    return perform_request(method, url, props, content, nullptr, legacy_form.get(), false,
                           JsonResponseMode::normal, nullptr, nullptr, addresses);
}

bool CRoute4Me::request_json(ReqType method, const char *url, Json::Value& props, Json::Value& content,
                            JsonResponseMode mode)
{
    return perform_request(method, url, props, content, nullptr, nullptr, true, mode);
}

bool CRoute4Me::perform_request(ReqType method, const char *url, Json::Value& props, Json::Value& content,
                                curl_mime *form, curl_httppost *legacy_form, bool json_headers,
                                JsonResponseMode mode, const std::string* encoded_form)
{
    return perform_request(method, url, props, content, form, legacy_form, json_headers, mode, encoded_form, nullptr);
}

bool CRoute4Me::perform_request(ReqType method, const char *url, Json::Value& props, Json::Value& content,
                                curl_mime *form, curl_httppost *legacy_form, bool json_headers,
                                JsonResponseMode mode, const std::string* encoded_form, const char* sensitive_header)
{
    return perform_request(method, url, props, content, form, legacy_form, json_headers, mode,
                           encoded_form, sensitive_header, nullptr);
}

bool CRoute4Me::perform_request(ReqType method, const char *url, Json::Value& props, Json::Value& content,
                                curl_mime *form, curl_httppost *legacy_form, bool json_headers,
                                JsonResponseMode mode, const std::string* encoded_form, const char* sensitive_header,
                                const Json::Value* optimization_addresses)
{
    const bool job_response = mode == JsonResponseMode::job || mode == JsonResponseMode::job_status;
    const bool optional_json = mode == JsonResponseMode::optional_json;
    const bool strict_200 = mode == JsonResponseMode::strict_200 || mode == JsonResponseMode::json_value_200;
    const bool strict_json_response = optional_json || strict_200 || mode == JsonResponseMode::strict ||
                                      mode == JsonResponseMode::strict_no_redirect || mode == JsonResponseMode::destination_count ||
                                      mode == JsonResponseMode::json_value || mode == JsonResponseMode::dictionary;
    const bool report_download = mode == JsonResponseMode::report_download;
    const bool raw_receipt = mode == JsonResponseMode::raw_receipt;
    const bool raw_response = mode == JsonResponseMode::raw || report_download || raw_receipt;
    if (!m_curl) {
        m_err_code = ERR_CURL;
        m_err_msg = "cannot init curl lib";
        return false;
    }
    std::string payload;
    std::string body;
    std::string req;
    std::string receipt_headers;
    std::optional<JobHeaders> job_headers;
    if (job_response)
        job_headers.emplace();
    if (mode == JsonResponseMode::job_status)
        job_headers->running_time.emplace();
    if (mode != JsonResponseMode::normal) {
        m_raw_resp.clear();
        m_json_resp = Json::Value();
    }
    if (!make_arg(m_curl, url, props, req)) {
        m_err_code = ERR_CURL;
        m_err_msg = "cannot encode request URL";
        return false;
    }
    if (encoded_form)
        payload = *encoded_form;
    else if (optimization_addresses) {
        // FastWriter orders these two fixed members as addresses, parameters.
        // Serialize their values with the same writer, without copying the
        // borrowed address tree into a temporary JSON object. Only the complete
        // object receives the default writer's terminating newline.
        Json::FastWriter writer;
        writer.omitEndingLineFeed();
        const std::string addresses = writer.write(*optimization_addresses);
        const std::string parameters = writer.write(content);
        payload = "{\"addresses\":";
        payload += addresses;
        payload += ",\"parameters\":";
        payload += parameters;
        payload += "}\n";
    }
    else if (!content.isNull())
        payload = Json::FastWriter().write(content);

    std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers(nullptr, curl_slist_free_all);
    if (report_download) {
        const std::string format = props["format"].asString();
        const char* accept = "Accept: application/vnd.openxmlformats-officedocument.spreadsheetml.sheet";
        if (format == "csv") accept = "Accept: text/csv";
        if (format == "pdf") accept = "Accept: application/pdf";
        headers.reset(curl_slist_append(nullptr, accept));
        if (!headers) {
            m_err_msg = curl_easy_strerror(CURLE_OUT_OF_MEMORY);
            m_err_code = ERR_CURL;
            return false;
        }
    } else if (json_headers) {
        // libcurl supplies the multipart Content-Type and boundary for MIME
        // forms. New form calls request a JSON response without overriding it.
        const char* content_type = (form || optional_json) ? nullptr : encoded_form ?
            "Content-Type: application/x-www-form-urlencoded" : "Content-Type: application/json";
        for (const char* header : {content_type, "Accept: application/json", sensitive_header}) {
            if (!header || !*header) continue;
            curl_slist* extended = curl_slist_append(headers.get(), header);
            if (!extended) {
                m_err_code = ERR_CURL;
                m_err_msg = curl_easy_strerror(CURLE_OUT_OF_MEMORY);
                return false;
            }
            headers.release();
            headers.reset(extended);
        }
    }

    // Detach request-owned buffers, headers and forms before their owners leave scope.
    std::unique_ptr<CURL, decltype(&curl_easy_reset)> reset_on_exit(m_curl, curl_easy_reset);
    auto transfer = [&](ReqType verb, const char *target) {
        curl_easy_reset(m_curl);
        CURLcode result = CURLE_OK;
        auto set = [&](CURLoption option, auto value) {
            if (result == CURLE_OK)
                result = curl_easy_setopt(m_curl, option, value);
        };
        set(CURLOPT_URL, target);
        set(CURLOPT_WRITEFUNCTION, read_http_resp);
        set(CURLOPT_WRITEDATA, static_cast<void*>(&body));
        if (job_response) {
            set(CURLOPT_HEADERFUNCTION, read_job_headers);
            set(CURLOPT_HEADERDATA, static_cast<void*>(&*job_headers));
        } else if (raw_receipt) {
            set(CURLOPT_HEADERFUNCTION, read_receipt_headers);
            set(CURLOPT_HEADERDATA, static_cast<void*>(&receipt_headers));
        }
        set(CURLOPT_USERAGENT, "libcurl-agent/1.0");
        if (headers)
            set(CURLOPT_HTTPHEADER, headers.get());
        if (m_verbose && !sensitive_header)
            set(CURLOPT_VERBOSE, 1L);
        switch (verb) {
            case REQ_GET:
                set(CURLOPT_HTTPGET, 1L);
                break;
            case REQ_DELETE:
            case REQ_PUT:
                set(CURLOPT_CUSTOMREQUEST, verb == REQ_PUT ? "PUT" : "DELETE");
                if (form && verb == REQ_PUT)
                    set(CURLOPT_MIMEPOST, form);
                else
                    set(CURLOPT_POSTFIELDS, payload.c_str());
                break;
            case REQ_PATCH:
                set(CURLOPT_CUSTOMREQUEST, "PATCH");
                set(CURLOPT_POSTFIELDS, payload.c_str());
                break;
            case REQ_POST:
                if (form)
                    set(CURLOPT_MIMEPOST, form);
                else if (legacy_form) {
                    if (result == CURLE_OK)
                        result = set_legacy_form(m_curl, legacy_form);
                }
                else
                    set(CURLOPT_POSTFIELDS, payload.c_str());
                break;
        }
        return result == CURLE_OK ? curl_easy_perform(m_curl) : result;
    };

    CURLcode res = transfer(method, req.c_str());
    if (res == CURLE_OK && method == REQ_PUT && !strict_200 && mode != JsonResponseMode::strict_no_redirect) {
        long status = 0;
        res = curl_easy_getinfo(m_curl, CURLINFO_RESPONSE_CODE, &status);
        if (res == CURLE_OK && (status == 301 || status == 302 || status == 303 ||
                                status == 307 || status == 308)) {
            char *location = nullptr;
            res = curl_easy_getinfo(m_curl, CURLINFO_REDIRECT_URL, &location);
            if (res == CURLE_OK && location) {
                if (!same_https_origin(req.c_str(), location)) {
                    m_err_code = ERR_CURL_RESP;
                    m_err_msg = "refused PUT redirect outside the original HTTPS origin";
                    return false;
                }
                // CURL owns location until the handle is reset for the next transfer.
                const std::string target(location);
                body.clear();
                res = transfer(status == 303 ? REQ_GET : REQ_PUT, target.c_str());
            }
        }
    }
    if (res != CURLE_OK) {
        m_err_code = ERR_CURL_RESP;
        m_err_msg = curl_easy_strerror(res);
        return false;
    }
    if (mode != JsonResponseMode::normal) {
        long status = 0;
        res = curl_easy_getinfo(m_curl, CURLINFO_RESPONSE_CODE, &status);
        if (res != CURLE_OK) {
            m_err_code = ERR_CURL_RESP;
            m_err_msg = curl_easy_strerror(res);
            return false;
        }
        m_raw_resp.swap(body);
        if (raw_receipt) {
            m_json_resp["status"] = Json::Int64(status);
            m_json_resp["headers"] = receipt_headers;
        }
        const bool job_result_available = mode == JsonResponseMode::job_status && status == 303;
        if ((strict_200 && status != 200) || ((status < 200 || status >= 300) && !job_result_available)) {
            m_err_code = ERR_HTTP;
            m_err_msg = "HTTP status " + std::to_string(status);
            return false;
        }
        if (raw_response)
            return true;
        if (mode == JsonResponseMode::empty_204) {
            if (status != 204) {
                m_err_code = ERR_HTTP;
                m_err_msg = "expected HTTP 204, received " + std::to_string(status);
                return false;
            }
            if (!m_raw_resp.empty()) {
                m_err_code = ERR_JSON;
                m_err_msg = "expected an empty HTTP 204 response";
                return false;
            }
            return true;
        }
        if (optional_json && m_raw_resp.empty()) return true;
        Json::Value data;
        if (m_raw_resp.empty()) {
            if (!(job_response && status == 202) && !(job_result_available && !job_headers->location.empty())) {
                m_err_code = ERR_CURL_EMPTY;
                m_err_msg = "empty http response";
                return false;
            }
        } else {
            Json::CharReaderBuilder reader;
            reader["failIfExtra"] = true;
            if (strict_json_response || (job_response && method == REQ_GET))
                Json::CharReaderBuilder::strictMode(&reader.settings_);
            if (optional_json || mode == JsonResponseMode::destination_count || mode == JsonResponseMode::json_value ||
                mode == JsonResponseMode::json_value_200)
                reader["strictRoot"] = false;
            std::string errors;
            if (!std::unique_ptr<Json::CharReader>(reader.newCharReader())->parse(
                    m_raw_resp.data(), m_raw_resp.data() + m_raw_resp.size(), &data, &errors)) {
                m_err_code = ERR_JSON;
                m_err_msg = job_response ? "invalid JSON job response" : "invalid JSON response";
                return false;
            }
            if (mode != JsonResponseMode::dictionary && data.isObject() && data.isMember("errors")) {
                m_json_resp = data;
                m_err_code = ERR_API;
                m_err_msg = job_response ? "route4me API errors in job response" : "route4me API errors in response";
                return false;
            }
        }
        if (job_response) {
            m_json_resp["status"] = static_cast<int>(status);
            m_json_resp["jobId"] = job_headers->id;
            m_json_resp["location"] = job_headers->location;
            if (job_headers->running_time)
                m_json_resp["runningTime"] = *job_headers->running_time;
            m_json_resp["data"] = data;
        } else {
            m_json_resp = std::move(data);
        }
        return true;
    }
    if(body.empty())
    {
        m_err_code = ERR_CURL_EMPTY;
        m_err_msg = "empty http response";
        return false;
    }
    m_raw_resp.swap(body);
    Json::Reader reader;
    if(!reader.parse(m_raw_resp, m_json_resp, false))
    {
        m_json_resp = Json::Value(Json::nullValue);
        m_err_code = ERR_JSON;
        m_err_msg = "json parse error(s):\n" + reader.getFormattedErrorMessages();
		return false;
    }
    if(m_json_resp.isObject() && m_json_resp.isMember("errors"))
    {
        m_err_code = ERR_API;
        m_err_msg = "route4me api errors:\n" + Json::StyledWriter().write(m_json_resp["errors"]);
		return false;
    }
    return true;
}

///////////////////////////////////////////////////////////////////////////////
// Validation of parameters and general state

bool CRoute4Me::validate(const Json::Value& v, const CRoute4Me::key2tp *p, int n, const char **required, int rn)
{
    m_err_code = 0;
    if(!m_curl)
    {
        m_err_code = ERR_CURL;
        m_err_msg = std::string("cannot init curl lib");
        return false;
    }
    if(!v.isObject())
    {
        m_err_code = ERR_SYNTAX;
        m_err_msg = std::string("expect valid json object");
        return false;
    }
    if(p && n)
    {
        for(int i = 0; i < n; i++)
        {
            if(v.isMember(p[i].key) && !v[p[i].key].isConvertibleTo(p[i].tp))
            {
                m_err_code = ERR_PARAM_TP;
                m_err_msg = std::string("wrong type of param: ") + p[i].key;
                return false;
            }
        }
    }
    if(required && rn)
    {
        for(int i = 0; i < rn; i++)
        {
            if(!v.isMember(required[i]))
            {
                m_err_code = ERR_PARAM;
                m_err_msg = std::string("expect param: ") + required[i];
                return false;
            }
        }
    }
    return true;
}

int check_required(const Json::Value& v, const char *params[], int n)
{
    for(int i = 0; i < n; i++) if(!v.isMember(params[i])) return i+1;
    return 0;
}

///////////////////////////////////////////////////////////////////////////////
// Addresses

CAddressArray::CAddressArray() :
    m_list(Json::arrayValue)
{}

CAddressArray::CAddressArray(const Json::Value& addr_list) :
    m_list(addr_list)
{
    if(!m_list.isArray())
        m_list = Json::Value(Json::arrayValue);
}

bool CAddressArray::add_address(const Json::Value& value)
{
    static const char *required[] = {"address", "lat", "lng"};
    bool valid = value.isObject() && !check_required(value, required, sizeof(required)/sizeof(const char*));
    if(valid) m_list.append(value);
    return valid;
}

int CRoute4Me::update_address(const char* route_id, const char* destination_id, const Json::Value& data)
{
    if (!route_id || !*route_id || !destination_id || !*destination_id) {
        m_err_code = ERR_PARAM;
        m_err_msg = "route_id and route_destination_id must be nonempty";
        return m_err_code;
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    query["route_id"] = route_id;
    query["route_destination_id"] = destination_id;
    if (!validate(query))
        return m_err_code;
    if (!data.isObject()) {
        m_err_code = ERR_PARAM_TP;
        m_err_msg = "expect destination data as a JSON object";
        return m_err_code;
    }
    Json::Value body(data);
    request_json(REQ_PUT, R4_ADDRESS_HOST, query, body, JsonResponseMode::strict);
    return m_err_code;
}

int CRoute4Me::request_destination_query_v5(DestinationQuery operation, const std::string& selector, const Json::Value& data)
{
    m_json_resp = Json::Value();
    m_raw_resp.clear();
    const bool item = operation == DestinationQuery::item;
    const bool order = operation == DestinationQuery::by_order;
    const bool label = operation == DestinationQuery::label;
    const bool columns = operation == DestinationQuery::columns;
    const bool edit = operation == DestinationQuery::edit_columns;
    const bool list = operation == DestinationQuery::list;
    const bool sequence = operation == DestinationQuery::sequence;
    if (m_key.empty() || ((item || order || label || columns) && selector.empty())) {
        m_err_msg = "expect API key and nonempty destination query selector";
        return m_err_code = ERR_PARAM;
    }
    const auto strings = [](const Json::Value& value) {
        if (!value.isArray()) return false;
        for (const auto& entry : value) if (!entry.isString()) return false;
        return true;
    };
    if ((edit || list || sequence) && !data.isObject()) {
        m_err_msg = "expect a destination request object";
        return m_err_code = ERR_PARAM_TP;
    }
    if (list && (!data.isMember("filters") || !data["filters"].isObject())) {
        m_err_msg = "expect destination list filters as an object";
        return m_err_code = ERR_PARAM_TP;
    }
    if (edit && (!data.isMember("columns_configurator_key") || !data["columns_configurator_key"].isString() ||
            data["columns_configurator_key"].asString().empty() || !data.isMember("order") || !strings(data["order"]))) {
        m_err_msg = "expect columns_configurator_key and a string-array order";
        return m_err_code = ERR_PARAM_TP;
    }
    if (sequence) {
        bool valid = data.isMember("coordinates") && data["coordinates"].isArray() && !data["coordinates"].empty();
        if (valid) for (const auto& point : data["coordinates"])
            valid = valid && point.isObject() && point.isMember("lat") && point["lat"].isNumeric() &&
                point.isMember("lng") && point["lng"].isNumeric();
        if (!valid) {
            m_err_msg = "expect nonempty coordinates with numeric lat and lng";
            return m_err_code = ERR_PARAM_TP;
        }
    }
    Json::Value query(Json::objectValue);
    query["api_key"] = m_key;
    if (label) query["label_code"] = selector;
    if (columns) query["columns_configurator_key"] = selector;
    if (!validate(query)) return m_err_code;
    std::string url("https://wh.route4me.com/modules/api/v5.0/route-destinations");
    if (item || order) {
        std::string encoded;
        if (!encode_path_segment(m_curl, selector, encoded)) {
            m_err_msg = "cannot encode destination query identifier";
            return m_err_code = ERR_CURL;
        }
        url += order ? "/order/" : "/";
        url += encoded;
    } else if (label) url += "/sorting";
    else if (columns || edit) url += "/columns";
    else if (list) url += "/list";
    else if (sequence) url += "/sequence";
    else url += "/list/fields";
    const auto method = edit ? REQ_PUT : (list || sequence) ? REQ_POST : REQ_GET;
    Json::Value body(data);
    if (!request_json(method, url.c_str(), query, body, JsonResponseMode::strict)) return m_err_code;
    const Json::Value& reply = m_json_resp;
    bool valid = reply.isObject();
    if (valid) {
        if (order || list) valid = reply["items"].isArray();
        else if (columns) valid = reply["categories"].isArray() && strings(reply["order"]) && strings(reply["default_order"]);
        else if (edit) valid = strings(reply["order"]);
        else if (operation == DestinationQuery::fields) valid = reply["fields"].isArray();
        else if (sequence) {
            valid = reply["optimized_sequence"].isArray();
            if (valid) for (const auto& index : reply["optimized_sequence"])
                valid = valid && (index.type() == Json::intValue || index.type() == Json::uintValue) &&
                    (index.type() != Json::intValue || index.asInt64() >= 0);
        }
    }
    if (!valid) {
        m_err_msg = "unexpected destination query response shape";
        return m_err_code = ERR_JSON;
    }
    return m_err_code;
}

int CRoute4Me::get_route_destination_v5(const std::string& destination_id)
{
    return request_destination_query_v5(DestinationQuery::item, destination_id, Json::Value());
}

int CRoute4Me::get_route_destination_by_label_v5(const std::string& label_code)
{
    return request_destination_query_v5(DestinationQuery::label, label_code, Json::Value());
}

int CRoute4Me::get_route_destinations_by_order_v5(const std::string& order_uuid)
{
    return request_destination_query_v5(DestinationQuery::by_order, order_uuid, Json::Value());
}

int CRoute4Me::get_route_destination_columns_v5(const std::string& columns_configurator_key)
{
    return request_destination_query_v5(DestinationQuery::columns, columns_configurator_key, Json::Value());
}

int CRoute4Me::get_route_destination_fields_v5()
{
    return request_destination_query_v5(DestinationQuery::fields, "", Json::Value());
}

int CRoute4Me::get_route_destinations_list_v5(const Json::Value& data)
{
    return request_destination_query_v5(DestinationQuery::list, "", data);
}

int CRoute4Me::get_route_destination_sequence_v5(const Json::Value& data)
{
    return request_destination_query_v5(DestinationQuery::sequence, "", data);
}

int CRoute4Me::update_route_destination_columns_v5(const Json::Value& data)
{
    return request_destination_query_v5(DestinationQuery::edit_columns, "", data);
}

int CRoute4Me::get_address(const char* route_id, const char* dest_id)
{
    static const char *m[] = {"api_key", "route_id", "route_destination_id"};
    Json::Value props(Json::objectValue);
    props["api_key"] = m_key;
    props["route_id"] = route_id;
    props["route_destination_id"] = dest_id;
    if(!validate(props, CRoute4Me::get_route_address_req, sizeof(CRoute4Me::get_route_address_req)/sizeof(CRoute4Me::key2tp),
                 m, sizeof(m)/sizeof(const char*)))
        return m_err_code;
    Json::Value null;
    request(CRoute4Me::REQ_GET, CRoute4Me::R4_ADDRESS_HOST, props, null);
    return m_err_code;
}
///////////////////////////////////////////////////////////////////////////////
