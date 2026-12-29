/**
 *
 * Rout4me API C++ client
 *
 */

#ifndef __cpproute4me_route4me__
#define __cpproute4me_route4me__

#include <initializer_list>
#include <string>
#include <vector>
#include <json/json.h>

// Define ROUTE4ME_WARN_LEGACY_ENDPOINTS=1 on a consumer target to diagnose calls.
#if defined(ROUTE4ME_WARN_LEGACY_ENDPOINTS) && ROUTE4ME_WARN_LEGACY_ENDPOINTS
#define ROUTE4ME_DEPRECATED_ENDPOINT(date) [[deprecated("Route4Me legacy endpoint. Deprecation date " date)]]
#define ROUTE4ME_DEPRECATED_METHOD(replacement) [[deprecated("Use " replacement " instead")]]
#else
#define ROUTE4ME_DEPRECATED_ENDPOINT(date)
#define ROUTE4ME_DEPRECATED_METHOD(replacement)
#endif

class CAddressArray;
struct curl_httppost;
struct curl_mime;

struct Member
{
    std::string email;
    std::string password1;
    std::string password2;
    std::string session_guid;
    std::string format;
    std::string plan;
    std::string member_type;
    std::string industry;
    std::string first_name;
    std::string last_name;
    int check_terms;
    std::string device_type;
};

struct MapPoint
{
    double lat;
    double lng;
};

struct AddressData
{
    std::string zipCode;
    std::string houseNumber;
};

///////////////////////////////////////////////////////////////////////////////

/** \brief Rout4me API C++ wrapper
*
*/
class CRoute4Me
{
protected:
    void *m_curl;
    std::string m_key;
    std::string m_raw_resp;
    Json::Value m_json_resp;
    std::string m_err_msg;
    int m_err_code;
    struct curl_httppost *formpost;
    bool m_verbose;

public:
    /** \brief Constructs a wrapper by Key
    * \param key A key to use on connect to API ('api_key' field)
    */
    CRoute4Me(const char *key, bool verbose = false);

    /** \brief Deconstructs a wrapper
    *
    */
    ~CRoute4Me();

    /** \brief Global init
    *
    */
    static void init();

    /** \brief Global cleanup
    *
    */
    static void cleanup();

    /** \brief Error code of the last request.
    * \return diagnostic error code
    */
    int get_err_code() { return m_err_code; }

    /** \brief Error message for the last error occurred in requests.
    * \return diagnostic error message
    */
    std::string get_err_msg() { return m_err_msg; }

    /** \brief Returns raw response on the last request.
    * \return raw response string
    */
    std::string get_raw_resp() { return m_raw_resp; }

    /** \brief Returns parsed response on the last request.
    * \return parsed as json response string
    */
    const Json::Value& get_json_resp() { return m_json_resp; }

public:
    enum ReqType
    {
        REQ_GET,
        REQ_DELETE,
        REQ_PUT,
        REQ_POST,
        REQ_PATCH
    };
    struct key2tp
    {
        const char *key;
        Json::ValueType tp;
    };
    struct http_resp
    {
        char *memory;
        size_t size;
    };    
public:
    ///////////////////
    // actual api calls

    /** \brief Gets a status update on all the pending (queued) 
    * optimization problems for a specific API key.
    * \param props api call parameters
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_route_q(Json::Value& props);
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_route_q();

    /** \brief Gets a status update on all
    * optimization problems for a specific API key.
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int get_multiple_routes();

    /** \brief Gets a Route by ID.
    * \param route_id route ID
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int get_route_by_id(const char *route_id);

    /** \brief Gets info about a Route.
    * \param props api call parameters
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int get_route(Json::Value& props);

    /** \brief Gets routes by path points
    * \param route id
    * \param route_path_output
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int get_route_path_points(const char* route_id, const char* route_path_output);

    /** \brief Gets routes by directions
    * \param route id
    * \param directions - 1 or 0
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int get_route_directions(const char* route_id, int directions);

    /** \brief Gets routes by query
    * \param route id
    * \param query - text pattern
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int get_route_query(const char* route_id, const char* query);

    /** \brief Add address to specific route
    * \param route id
    * \param address as JSON object
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int add_route_destinations(const char*, Json::Value&);

    /** \brief Remove address from system
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int remove_address_from_route(const char* route_id, const char* destination_id);

    /** Move addresses to the target route with a V4 route JSON update. Supply
     * the complete caller-defined route object, including ordered addresses and
     * extension fields. Read the updated route with get_json_resp().
     */
    int move_addresses_from_route(const std::string& target_route_id, Json::Value route);

    /** Remove one destination from the specified route via the v4 route endpoint.
     * Returns zero when the service confirms deletion with a boolean deleted field.
     */
    int remove_route_destination(const char* route_id, const char* destination_id);

    /** Move a destination using the documented multipart POST operation.
     * An omitted after_destination_id leaves placement to the service.
     */
    int move_route_destination(const char* to_route_id, const char* destination_id,
                               const char* after_destination_id = nullptr);

    /** Delete explicit destinations using a multipart POST. IDs must be a
     * nonempty array of positive integers or positive decimal strings. Their
     * order and duplicates are preserved in the comma-separated form field.
     */
    int delete_route_destinations(const Json::Value& destination_ids);

    /** V5 destination writes. PUT sends an unchanged object to the collection
     * (the documented visited example includes route_id, route_destination_id,
     * is_visited, lat and lng). DELETE encodes one destination ID in the path.
     * Both preserve the returned destination object and enforce HTTP/JSON errors.
     */
    int update_route_destination_v5(const Json::Value& data);
    int delete_route_destination_v5(const char* destination_id);

    /** \brief Update route with JSON data
    * \param route id
    * \param destination id
    * \param JSON object
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int update_route(const char* route_id, const char* dest_id, const Json::Value& fields);

    /** \brief Update route with JSON data
    * \param route id
    * \param JSON object
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int update_route(const char *route_id, const Json::Value& value);

    /** Update a route with an unchanged JSON object and scalar query options.
     * Options include reoptimize and remaining. The explicit route ID and the
     * constructor API key take precedence. Existing overloads are unchanged.
     */
    int update_route(const char* route_id, const Json::Value& body, const Json::Value& options);

    /** Reoptimize/resequence a route through the v3 GET endpoint. The optimize
     * value is sent unchanged; disable_optimization is sent as 0 or 1.
     */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int resequence_route(const char* route_id, const char* optimize, bool disable_optimization = false);

    /** Insert v5 route breaks. Supply route_id (string array), breaks (objects
     * with string type, integer duration and integer-array params), and explicit
     * boolean replace_existing_breaks. The body is copied unchanged. A boolean
     * status=true response is required; no replacement default or retry is added.
     */
    int insert_route_breaks(const Json::Value& data);

    /** Read v5 routes through the collection POST, preserving an object body
     * and scalar query options such as limit/offset. The constructor key wins.
     */
    int get_routes_v5(const Json::Value& data = Json::Value(Json::objectValue),
                       const Json::Value& options = Json::Value(Json::objectValue));

    /** Read the distinct POST /modules/api/v5.0/routes/list endpoint. Put route
     * selection in data.filters (for example filters.route_id); the object is
     * sent unchanged. The full data/links/meta response is retained.
     */
    int get_routes_list_v5(const Json::Value& data = Json::Value(Json::objectValue),
                          const Json::Value& options = Json::Value(Json::objectValue));

    /** Read GET /modules/webapi/v5.0/routes with scalar query options. This is
     * a separate endpoint from the API collection/list/pagination methods.
     */
    int get_routes_web_v5(const Json::Value& options = Json::Value(Json::objectValue));

    /** Read POST /modules/api/v5.1/routes. Filters, timezone, ordering and
     * pagination remain in the supplied object; no defaults or auto paging.
     * The complete object response, including data/links/meta, is retained.
     */
    int get_routes_by_filter_v51(const Json::Value& data);
    /** Look up candidate routes for a new destination using an unchanged object.
     * The response is an array of matches; this does not insert a destination.
     */
    int lookup_routes_for_new_destination_v5(const Json::Value& data);

    /** Dedicated v5 route custom-data endpoints. GET/PUT return a dictionary of
     * string or null values. PUT replaces the complete dictionary, preserving
     * the supplied keys and values without a custom_data wrapper.
     */
    int get_route_custom_data_v5(const char* route_id);
    int update_route_custom_data_v5(const char* route_id, const Json::Value& data);
    /** Read multiple routes in one request. IDs are a nonempty string array;
     * the complete response, including object/array data variants, is retained.
     */
    int get_bulk_route_custom_data_v5(const Json::Value& route_ids);
    int get_route_custom_data_keys_v5();

    /** Rename a route through the legacy action using URL-encoded form fields.
     * A boolean success response is required; the complete reply is retained.
     */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int rename_route(const std::string& route_id, const std::string& route_name);
    /** Legacy Python-compatible form export. Returns bytes in get_raw_resp(),
     * including an empty successful file; parsed JSON is null. The Python SDK
     * deprecates this endpoint in favor of the separate export_route_v5 method.
     */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int export_route_legacy(const std::string& route_id, const std::string& format = "csv");

    /** Retrieve a synchronous export from the v5 route-export service. Each column
     * becomes one form field in the supplied order. get_raw_resp() contains the file bytes.
     */
    int export_route_v5(const std::string& route_id, const std::string& format = "csv",
                        bool all_custom_fields = true, const std::vector<std::string>& columns = {});

    /** Read the distinct v5 pagination and fallback endpoints. Query options
     * are non-null scalars; page/per_page and other numeric values retain their
     * full width. No additional pages or fallback requests are made implicitly.
     */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_routes_paginated_v5(const Json::Value& options = Json::Value(Json::objectValue));
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_routes_fallback_paginated_v5(const Json::Value& options = Json::Value(Json::objectValue));
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_routes_fallback_v5(const Json::Value& options = Json::Value(Json::objectValue));

    /** Read route datatables with unchanged JSON object filters, or their
     * configuration. All v5 route-list methods retain the full JSON response
     * and use strict HTTP/JSON error handling.
     */
    int get_route_datatable_v5(const Json::Value& data);
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_route_fallback_datatable_v5(const Json::Value& data);
    int get_route_datatable_config_v5();
    int get_route_fallback_datatable_config_v5();

    /** Read the current v5 route status. The route ID is one encoded path component. */
    int get_route_status(const char* route_id);

    /** Read v5 status history. Options are non-null scalars; documented fields
     * are order_by (asc/desc) and integer start/end Unix timestamps. The
     * constructor API key overrides any api_key option.
     */
    int get_route_status_history(const char* route_id,
                                 const Json::Value& options = Json::Value(Json::objectValue));

    /** Submit an unchanged JSON object containing status, lat, lng and optional
     * event_timestamp. The service validates status transitions and fields.
     */
    int update_route_status(const char* route_id, const Json::Value& data);

    /** Request a status rollback using the documented v5 GET operation. */
    int rollback_route_status(const char* route_id);

    /** Set a nonempty array of nonempty string route IDs to planned. Order and
     * duplicates are preserved in the route_ids JSON body.
     */
    int set_routes_planned(const Json::Value& route_ids);

    /** Update one or more destination statuses on /route-stop-status, separately
     * from the whole-route status methods. IDs must be a nonempty JSON integer
     * array; order, duplicates and integer width are preserved. status is exactly
     * Skipped, Completed, Failed or Empty. Success requires boolean status=true
     * in the response; false returns ERR_API. The complete reply remains available.
     */
    int update_route_stop_status(const Json::Value& destination_ids, const char* status);

    /** \brief Clone the route
    * \param route id
    * \param to - redirect to page or return JSON for "none"
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int duplicate_route(const char* route_id, const char* to = "none");

    /** \brief Delete a Route by ID.
    * \param route_id route ID
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int delete_route(const char *route_id);

    /** \brief Merge routes
    * \param route_ids - comma separated list of routes
    * \param depot_address
    * \param point - lattitide and longtitude of depot
    * \param remove_origin
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int merge_routes(const char* route_ids, const char* depot_address, MapPoint point, bool remove_origin = false);

    /** \brief Share route
    * \param route_id route ID
    * \param email - send route data there
    * \param format
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int share_routes(const char* route_id, const char* email, const char* format = "json");

    /** \brief Returns route destination details.
    * \param route_id
    * \param destination id
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_address(const char* route_id, const char* destination_id);

    /** Update a destination through PUT /api.v4/address.php. The JSON object
     * is sent unchanged, including custom_fields when supplied by the caller.
     */
    int update_address(const char* route_id, const char* destination_id, const Json::Value& body);

    /** V5 destination queries. IDs are encoded path components; label/configuration
     * selectors are encoded query values. Complete response objects are retained.
     */
    int get_route_destination_v5(const std::string& destination_id);
    int get_route_destination_by_label_v5(const std::string& label_code);
    int get_route_destinations_by_order_v5(const std::string& order_uuid);
    int get_route_destination_columns_v5(const std::string& columns_configurator_key);
    int get_route_destination_fields_v5();
    /** Send one list request with an unchanged object containing filters.
     * Pagination, field selection and ordering stay in the body. No auto paging.
     */
    int get_route_destinations_list_v5(const Json::Value& data);
    /** Calculate an index sequence from an unchanged coordinates array of lat/lng
     * objects. This returns optimized_sequence without applying it to a route.
     */
    int get_route_destination_sequence_v5(const Json::Value& data);
    /** Save columns_configurator_key and an ordered string array named order. */
    int update_route_destination_columns_v5(const Json::Value& data);

    /** \brief Add route notes
    * \param route_id
    * \param destination_id
    * \param notes A complete JSON object or plain note text. JSON objects are
    * sent as objects; all other strings retain their plain-text representation.
    * A null pointer returns ERR_PARAM without sending a request.
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int add_route_notes(const char* route_id, const char* destination_id, const char* notes);

    /** Get v5 address barcodes with an unchanged query object.
    * Known filters: string route_id, integer route_destination_id, nonnegative
    * integer limit and optional string cursor. A null/empty cursor is omitted.
    * Other non-null scalar filters are forwarded; no defaults are added.
    * Read the server JSON, including next_page_cursor, through get_json_resp().
    */
    int get_address_barcodes(const Json::Value& filters);

    /** Save v5 address barcodes using an unchanged JSON object.
    * Supply route_id, route_destination_id and a barcodes array containing the
    * scan data. The constructor supplies the API key in the query string.
    */
    int save_address_barcodes(const Json::Value& data);

    /** \brief Get route notes
    * \param route_id
    * \param destination id
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_route_notes(const char* route_id, const char* destination_id);

    /** List the v5 custom note types. The server returns an array. */
    int get_custom_note_types_v5();
    /** Submit a custom note type definition with its type and values as JSON. */
    int create_custom_note_type_v5(const Json::Value& definition);
    /** Use the v4 custom note type collection. Mutations return result and affected. */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_custom_note_types_v4();
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int create_custom_note_type_v4(const Json::Value& definition);
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int delete_custom_note_type_v4(Json::Int64 id);

    /** JSON operations on /modules/api/v5.0/notes. Bodies and complete replies
     * are preserved. Create requires route_id and strNoteContents strings;
     * bulk creation accepts an object with a nonempty notes array. File fields
     * remain JSON values: these methods do not open or upload local files.
     */
    int create_note_v5(const Json::Value& data);
    int bulk_create_notes_v5(const Json::Value& data);
    int get_note_v5(const char* note_id);
    int update_note_v5(const char* note_id, const Json::Value& data);
    int delete_note_v5(const char* note_id);
    /** Read one page. IDs are encoded path components; optional page/per_page
     * must be positive JSON integers. Other query options are non-null scalars.
     * Constructor authentication overrides any api_key option. No auto paging.
     */
    int get_notes_by_route_v5(const char* route_id, const Json::Value& options = Json::Value(Json::objectValue));
    int get_notes_by_destination_v5(const char* destination_id, const Json::Value& options = Json::Value(Json::objectValue));
    /** These /notes/custom-types operations return status/data envelopes and
     * are distinct from the existing /custom-note-type methods above.
     */
    int get_notes_custom_types_v5();
    int create_notes_custom_type_v5(const Json::Value& definition);

    /** \brief Set GPS point.
    * \param props api call parameters
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int set_gps(Json::Value& props);

    /** \brief Reoptimize the problem.
    * \param opt_id optimization problem ID
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int reoptimize(const char *opt_id);

    /** \brief Solve optimization problem.
    * \param addr list of addresses for the optimization problem
    * \param props api call parameters
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int run_optimization(const CAddressArray& addr, Json::Value& props);

    /** \brief Returns optimization problem.
    * \param optimization problem id
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_optimization(const char* optimization_problem_id);

    /** \brief List a page of optimization problems.
    * \param states comma-separated optimization states
    * \param limit maximum number of problems to return
    * \param offset number of problems to skip
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_optimizations(const char* states, int limit, int offset);

    /** Update optimization settings, addresses or orders with an unchanged JSON
    * object body. Optional non-null scalar query options include reoptimize,
    * redirect, device_type and route_destination_id. The explicit optimization
    * ID and constructor API key take precedence over options.
    */
    int update_optimization(const char* optimization_problem_id, const Json::Value& body,
                            const Json::Value& options = Json::Value(Json::objectValue));

    /** Retrieve a hybrid optimization for target_date_string (yyyy-MM-dd) and
    * a local timezone offset in minutes. The date must be nonempty.
    */
    int get_hybrid_optimization(const char* target_date_string, int timezone_offset_minutes);
    /** Add depot address objects to one hybrid optimization. Setting delete_old_depots
     * to true requests removal of the existing depots before adding the new ones.
     */
    int add_hybrid_optimization_depots(const std::string& optimization_id, const Json::Value& depots,
                                       bool delete_old_depots = false);

    /** Predict optimization time from a JSON object, normally containing
    * parameters and addresses. The body is sent unchanged and the server
    * response remains available through the usual response accessors.
    */
    int predict_optimization_time(const Json::Value& body);

    /** Manage proof-of-delivery workflows at v5 /workflows. Create/update send
     * the supplied object unchanged. Item GUIDs are nonempty encoded strings.
     * List options: integer per_page, string cursor/search_query, and order_by
     * as an array of two-string pairs, encoded with explicit indices.
     * Reads and writes preserve their complete data envelopes; DELETE expects
     * a boolean status, with false returning ERR_API. No retries or pagination.
     */
    int create_pod_workflow(const Json::Value& data);
    int get_pod_workflows();
    int get_pod_workflows(const Json::Value& options);
    int get_pod_workflow(const std::string& workflow_guid);
    int update_pod_workflow(const std::string& workflow_guid, const Json::Value& data);
    int delete_pod_workflow(const std::string& workflow_guid);

    /** Manage v5 optimization profiles. List reads /data-list without filters.
    * Item IDs must be nonempty and are encoded as one path component.
    * Create/update preserve the supplied JSON object; the service validates
    * profile fields. Entity operations require an object with a nonempty items
    * array of objects, preserving all nested data. Responses retain their full
    * JSON envelopes. DELETE requires boolean status=true; empty replies fail.
    */
    int get_optimization_profiles_v5();
    int get_optimization_profile_v5(const char* profile_id);
    int create_optimization_profile_v5(const Json::Value& data);
    int update_optimization_profile_v5(const char* profile_id, const Json::Value& data);
    int delete_optimization_profile_v5(const char* profile_id);
    int save_optimization_profile_entities_v5(const Json::Value& data);
    int delete_optimization_profile_entities_v5(const Json::Value& data);

    /** \brief Removes optimization problem.
    * \param fields
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int remove_optimization(const Json::Value& fields);

    /** \brief Removes address from optimization problem.
    * \param address - id of the address
    * \param opt_id - id of the problem
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int remove_address_from_optimization(const char* address, const char* opt_id);

    /** \brief Adds address to optimization problem.
     * * \param opt_id - id of the problem
    * \param body - address data in JSON format
    * \param reoptimize
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int add_address_to_optimization(Json::Value body, const char* opt_id, bool reoptimize = false);

    /** \brief Add contacts to address book
    * \param props - contact data as json object
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int add_address_book_contacts(Json::Value& props);

    /** \brief Create a v4 address book contact with its member_id in both the query and body.
    * The contact must contain a positive integer member_id.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int create_address_book_contact_for_member_v4(const Json::Value& contact);

    /** \brief Get contacts from address book
    * \param text - search pattern
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_address_book_contacts_by_text(const char*);

    /** \brief Search or list v4 address book contacts with explicit query options.
    * Optional string fields: query, fields (comma-separated), and display.
    * Optional nonnegative integer fields: offset and limit; no defaults are added.
    * Other non-null scalar options are forwarded. Input is unchanged, and the
    * constructor supplies the API key. Empty string options are omitted.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int search_address_book_contacts(const Json::Value& filters);

    /** \brief get all contacts from address book
    * \param props - contact data as json object
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_address_book_contacts(const char* text);

    /** \brief get all contacts from address book
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_address_book_contacts();

    /** \brief List address book groups through the v5 API.
    * Uses the constructor's API key and leaves the server JSON in get_json_resp().
    * \return \c 0 if the response was successfully received, \c error code otherwise.
    */
    int get_address_book_groups();
    /** Read addresses matching v5 group rules. Pass a JSON object containing
    * rules and optional fields, order_by and bounding_box. The optional
    * display query selects all, routed or unrouted addresses.
    */
    int filter_address_book_groups_v5(const Json::Value& selection, const char* display = nullptr);
    /** Get one page of v4 groups using a nonnegative offset and positive limit. */
    int get_address_book_groups_v4(int offset, int limit);
    /** Read a v4 address book group using its nonempty string ID. */
    int get_address_book_group_v4(const char* group_id);
    /** Create a v4 group from its JSON fields, including nested filter rules. */
    int create_address_book_group_v4(const Json::Value& data);
    /** Update a v4 group. The explicit ID takes precedence over any group_id in data. */
    int update_address_book_group_v4(const char* group_id, const Json::Value& data);
    /** Delete a v4 group using a JSON group_id body. */
    int delete_address_book_group_v4(const char* group_id);
    /** Read contacts in one saved group and return the requested fields. */
    int get_address_book_group_contacts_v4(const char* group_id, const Json::Value& fields);
    /** Search using a filter object and optional fields, offset and limit.
    * app_version is an optional query parameter.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int search_address_book_groups_v4(const Json::Value& selection, const char* app_version = nullptr);

    /** \brief update contacts in address book
    * \param text - search pattern
    * \param props - new contact data as json object
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int update_address_book_contacts(const char* text, Json::Value& props);

    /** \brief Remove contacts from address book
    * \param text - search pattern
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int remove_address_book_contacts(const char* text);

    /** \brief Remove v4 address book contacts using a JSON address_ids body.
    * \param address_ids Nonempty array of integer or nonempty string identifiers.
    * Identifier values and the caller's array are left unchanged.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int remove_address_book_contacts_by_ids(const Json::Value& address_ids);

    /** Get one v5 address book contact by a nonempty identifier. */
    int get_address_book_contact_v5(const char* address_id);
    /** Search one bounded v5 contact page. The object must supply nonnegative
    * integer offset and positive integer limit; query, fields and display are
    * optional strings. Numeric scalar options retain their full width.
    * No additional pages are fetched. HTTP errors and malformed JSON are rejected.
    */
    int search_address_book_contacts_v5(const Json::Value& filters);
    /** Read one v5 locations list using a JSON object with filters, page/per_page,
    * ordering and field selection. Sends the object unchanged to the separate
    * address-book/locations/list endpoint; no defaults or extra pages are added.
    */
    int get_locations_list_v5(const Json::Value& options);
    /** Read combined location data and display configuration using POST.
    * All location read methods below send one unchanged JSON object, use the
    * constructor API key and retain the complete JSON/raw response. They add
    * no defaults, pagination requests or geographic transformations.
    */
    int get_locations_combined_v5(const Json::Value& options);
    /** Read location clusters and individual locations using POST. */
    int get_locations_clustering_v5(const Json::Value& options);
    /** Read location heatmap data and its field names using POST. */
    int get_locations_heatmap_v5(const Json::Value& options);
    /** Read territories with location counts using POST. */
    int get_locations_territories_v5(const Json::Value& options);
    /** Read the array of available export-column metadata using POST.
    * This reads metadata only; it does not start or download an export.
    */
    int get_locations_export_columns_v5(const Json::Value& options);
    /** Submit a location export using the supplied JSON object and constructor API key.
     * Read the HTTP status, jobId, location and data from get_json_resp().
     * An empty HTTP 202 response has null data. The tracking location is returned as supplied.
     */
    int export_locations_v5(const Json::Value& options);
    /** Read one v5 customers list using an unchanged JSON object. Uses the
    * separate customers/list resource; retains server items and metadata.
    * Both list methods use the constructor key and strict JSON error handling.
    */
    int get_customers_list_v5(const Json::Value& options);

    /** Create a v5 customer from an unchanged JSON object. */
    int create_customer_v5(const Json::Value& data);
    /** Read a customer by a nonempty ID encoded as one path component. */
    int get_customer_v5(const char* customer_id);
    /** Update a customer with PUT and an unchanged JSON object. */
    int update_customer_v5(const char* customer_id, const Json::Value& data);
    /** Delete one customer. Success is HTTP 204 with no response body;
     * get_raw_resp() is empty and get_json_resp() is null after success.
     */
    int delete_customer_v5(const char* customer_id);

    /** Driver reviews on /modules/api/v5.0/driver-reviews. Write bodies are
     * unchanged JSON objects, including fractional ratings and extension fields.
     * Review IDs are nonempty and encoded as one path component. Full JSON/raw
     * responses are retained; HTTP, JSON and explicit status=false replies fail.
     */
    int create_driver_review_v5(const Json::Value& data);
    int get_driver_review_v5(const char* review_id);
    /** Update with the documented PATCH or PUT verb, respectively. */
    int update_driver_review_v5(const char* review_id, const Json::Value& data);
    int update_driver_review_put_v5(const char* review_id, const Json::Value& data);
    /** Read one page without defaults or automatic paging. page is a nonnegative
     * integer and per_page a positive integer. rating accepts an integer or an
     * integer array; member_ids accepts an integer array and member_id an integer.
     * Arrays use repeated query names; other options are non-null scalars. Constructor
     * authentication overrides any api_key option, without changing the input.
     */
    int get_driver_reviews_v5(const Json::Value& options = Json::Value(Json::objectValue));
    /** Settings by a nonempty tracking number, or by the authenticated member. */
    int get_driver_review_settings_v5(const char* tracking_number);
    int get_driver_review_settings_by_member_v5();
    /** Send an unchanged JSON settings object. Does not open/upload local files. */
    int upload_driver_review_settings_v5(const Json::Value& data);

    /** Manage location types on the v5 address-book API.
     * List sends no filters or pagination body and retains data/meta/links.
     * Item IDs must be nonempty and are encoded as one path component.
     * Create/update send an unchanged JSON object; the service validates fields.
     * All operations expect JSON; DELETE requires boolean status=true for success.
     */
    int get_location_types_v5();
    int get_location_type_v5(const char* location_type_id);
    int create_location_type_v5(const Json::Value& data);
    int update_location_type_v5(const char* location_type_id, const Json::Value& data);
    int delete_location_type_v5(const char* location_type_id);

    /** Manage v5 facilities. Item IDs are nonempty encoded path components;
     * create/update send the caller's JSON object unchanged. DELETE returns
     * the server's remaining-facility array, without a job envelope.
     */
    int get_facilities_v5();
    int get_facilities_v5(const Json::Value& options);
    int get_facility_v5(const char* facility_id);
    int create_facility_v5(const Json::Value& data);
    int update_facility_v5(const char* facility_id, const Json::Value& data);
    int delete_facility_v5(const char* facility_id);
    int get_facility_types_v5();
    int get_facility_type_v5(Json::Int64 facility_type_id);
    /** Read v5 contacts with JSON fields, filters, ordering and optional offset/limit. */
    int search_address_book_contacts_by_payload_v5(const Json::Value& options);
    /** Read one page with optional page and per_page. GET uses scalar query
    * options and a comma-delimited fields string. POST accepts a JSON object.
    */
    int get_address_book_page_v5(const Json::Value& options);
    int get_address_book_page_by_payload_v5(const Json::Value& options);
    /** Read clustered contacts using query options or a JSON clustering/filter object. */
    int get_address_book_clusters_v5(const Json::Value& options);
    int get_address_book_clusters_by_payload_v5(const Json::Value& options);
    /** Get address custom fields as server JSON. */
    int get_address_book_custom_fields_v5();
    /** Get v5 contacts by a nonempty JSON array of integer identifiers. */
    int get_address_book_contacts_by_ids_v5(const Json::Value& address_ids);
    /** Create one v5 contact using a contact object and return the service JSON. */
    int create_address_book_contact_v5(const Json::Value& contact);
    /** Create a nonempty array of contact objects and return the server JSON. */
    int create_address_book_contacts_v5(const Json::Value& contacts);
    /** Apply the same fields to every supplied ID. The explicit IDs take
    * precedence over an address_ids field in changes. Inputs are preserved.
    */
    int update_address_book_contacts_by_ids_v5(const Json::Value& address_ids, const Json::Value& changes);
    /** Submit an update with a nonempty area filter and a changes object.
    * Returns the same job envelope as remove_address_book_contacts_by_ids_v5.
    */
    int update_address_book_contacts_by_areas_v5(const Json::Value& filter, const Json::Value& changes);
    /** Update one v5 contact. The identifier is encoded as one path component;
    * the supplied JSON object is sent without changing the caller's data.
    */
    int update_address_book_contact_v5(const char* address_id, const Json::Value& data);
    /** Submit v5 deletion of a nonempty array of integer identifiers.
    * On success get_json_resp() contains {status, jobId, location, data}, where
    * data is the server JSON or null for an empty HTTP 202 response.
    * A successful submission does not mean that the asynchronous job has finished.
    */
    int remove_address_book_contacts_by_ids_v5(const Json::Value& address_ids);
    /** Submit v5 deletion by an area filter object, sent unchanged as {filter: ...}.
    * Returns the same job response envelope as remove_address_book_contacts_by_ids_v5.
    */
    int remove_address_book_contacts_by_areas_v5(const Json::Value& filter);

    /** Submit an export with a nonempty integer ID array and filename.
    * Returns the existing {status, jobId, location, data} job envelope.
    * A queued response does not mean the export file is ready.
    */
    int export_address_book_contacts_by_ids_v5(const Json::Value& address_ids, const char* filename);
    /** Export contacts in a nonempty array of nonempty string territory IDs.
    * IDs and filename are sent in the JSON body without rewriting the IDs.
    */
    int export_address_book_contacts_by_area_ids_v5(const Json::Value& territory_ids, const char* filename);
    /** Export contacts using an object sent unchanged inside {filter: ...}.
    * The filter may include filename, query, bounding_box and selected_areas.
    * These calls submit once and do not poll or download the resulting file.
    */
    int export_address_book_contacts_by_areas_v5(const Json::Value& filter);

    /** Retrieve depot addresses. On success get_json_resp() holds the server JSON. */
    int get_address_book_depots_v5();

    /** Create a depot simulation from two CSV files and string-valued simulation fields.
    * Supply unprefixed field names. Read the service's JSON reply with get_json_resp().
    */
    int create_depot_simulation(const std::string& depots_file, const std::string& locations_file,
                                const Json::Value& fields);

    /** Update depot service form fields and retain the service reply in get_raw_resp(). */
    int update_simulation_depot(const std::string& depot_id, const Json::Value& fields);
    int update_depot_simulation_job(const std::string& job_id, const Json::Value& fields);

    /** Read depot-service resources on apps.route4me.com. Job views and job file downloads
     * use the supplied job ID. The jobs directory, item lookup and routes use the account key.
     * Use get_raw_resp() for file downloads. Other reads return parsed JSON.
     */
    int get_depot_service_docs();
    int get_depot_service_channel();
    int list_depot_simulation_jobs();
    int get_depot_simulation_job(const std::string& job_id, const std::string& page = "");
    int view_depot_simulation_job(const std::string& job_id, const std::string& page = "");
    int download_depot_simulation_job(const std::string& job_id);
    int get_depot_simulation_routes(const std::string& depot_id);
    /** Delete one depot simulation job. Success is an empty HTTP 204. */
    int delete_depot_simulation_job(const std::string& job_id);
    /** Read the status of an address book job once using its nonempty ID.
    * The envelope also exposes the runningTime header in seconds as a string.
    * HTTP 303 exposes the result location and final job state (processed or failed).
    */
    int get_address_book_job_status_v5(const char* job_id);
    /** Retrieve the result of an address book job once using its nonempty ID.
    * The HTTP status and server JSON are available in get_json_resp()["status"] and ["data"].
    */
    int get_address_book_job_result_v5(const char* job_id);

    /** \brief add avoidance zone
    * \param territory_id
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int add_avoidance_zone(const char* territory_id, Json::Value&);

    /** \brief get all avoidance zones
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int get_avoidance_zones();

    /** List avoidance zones using the v5 API. */
    int get_avoidance_zones_v5();

    /** \brief get avoidance zone
    * \param territory_id
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int get_avoidance_zone(const char* territory_id);

    /** \brief update avoidance zone
    * \param territory_id
    * \param new data as json object
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int update_avoidance_zone(const char* territory_id, Json::Value&);

    /** \brief remove avoidance zone
    * \param territory_id
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int remove_avoidance_zone(const char* territory_id);

    /** \brief create a territory
    * \param data as JSON object
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int add_territory(Json::Value& data);

    /** \brief Update an existing territory through the v4 endpoint.
    * \param territory_id Nonempty territory identifier.
    * \param data JSON object containing the updated territory fields; left unchanged.
    * \return 0 on success, otherwise an error code.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int update_territory(const char* territory_id, const Json::Value& data);

    /** \brief Create an automatic-territory job through the v5 endpoint.
    * \param data JSON object with an addresses array of objects containing id, lat and lng.
    * Optional mode defaults to 0; optional params defaults to an empty JSON array.
    * The caller's object is left unchanged. The response is available through get_json_resp().
    * \return 0 on success, otherwise an error code.
    */
    int create_automatic_territories_job(const Json::Value& data);

    /** \brief Retrieve an automatic-territory job status without polling.
    * \param job_id Nonempty job identifier, encoded as one URL path component.
    * \return 0 on success, otherwise an error code.
    */
    int get_automatic_territories_job_status(const char* job_id);

    /** \brief Retrieve an automatic-territory job result.
    * \param job_id Nonempty job identifier, encoded as one URL path component.
    * \return 0 on success, otherwise an error code.
    */
    int get_automatic_territories_job_result(const char* job_id);

    /** \brief List territories through the v5 endpoint.
    * \param include_addresses Whether addressing details are requested.
    * \return 0 on success, otherwise an error code.
    */
    int get_territories(bool include_addresses = true);

    /** \brief get a territory
    * \param territory_id
    * \param int addresses - if 1 then addresses will be included in response
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_territory(const char* territory_id);

    /** \brief get all territories
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_all_territories();

    /** \brief remove a territory
    * \param territory_id
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int remove_territory(const char* territory_id);

    /** \brief List v4 order custom field definitions using the constructor's API key. */
    int get_order_custom_user_fields();

    /** \brief Create a v4 order custom field definition.
     * Sends the supplied JSON object unchanged, including nested type information.
     * Results are available through get_json_resp().
     */
    int create_order_custom_user_field(const Json::Value& data);

    /** \brief Update a v4 order custom field definition.
     * Supply order_custom_field_id and the fields to change in a JSON object.
     * The object is sent unchanged; omitted fields are not inserted.
     */
    int update_order_custom_user_field(const Json::Value& data);

    /** \brief Delete a v4 order custom field definition by its positive integer ID. */
    int delete_order_custom_user_field(Json::Int64 field_id);

    /** Retrieve one page of archived v5 orders. The JSON object is sent unchanged;
     * cursor, per_page and filters are caller-selected. This does not archive orders. */
    int get_archived_orders_v5(const Json::Value& data);

    /** Search orders with an unchanged JSON object at /orders-platform.
     * This is distinct from the separately documented /orders/search resource. */
    int search_orders_platform(const Json::Value& data);

    /** Batch order writes on the v5 orders-platform API. Arrays must be
     * nonempty; order IDs are nonempty strings. Inputs and response envelopes
     * are preserved. Create/delete require boolean status; filtered update
     * also accepts the documented success flag. An async=true reply denotes
     * acceptance, not completed work. No polling or automatic retries occur.
     */
    int batch_create_orders_v5(const Json::Value& orders);
    int batch_delete_orders_v5(const Json::Value& order_ids);
    int batch_update_orders_v5(const Json::Value& order_ids, const Json::Value& changes);
    /** Supply data plus explicit search and/or filters objects, unchanged. */
    int batch_update_orders_by_filters_v5(const Json::Value& selection);

    /** Retrieve order groups at /orders/aggregation/combined. Supply an object
     * containing filters.scheduled_for_range and filters.statuses; it is preserved. */
    int get_order_groups_v5(const Json::Value& data);

    /** Assign an optimization profile to an order group. Read the service reply with get_raw_resp(). */
    int assign_optimization_profile_to_order_group_v5(const std::string& profile_id, const std::string& group_id);

    /** Read /orders/history. Optional order_id is an integer and tracking_number
     * is a string; other non-null scalar query options are forwarded unchanged. */
    int get_order_history_v5();
    int get_order_history_v5(const Json::Value& options);

    /** Manage /orders-platform/order-custom-user-fields definitions.
     * Create/update preserve JSON objects. Update/delete use a nonempty encoded
     * UUID path segment; they do not use v4 numeric field IDs in a DELETE body. */
    int get_order_platform_custom_fields();
    int create_order_platform_custom_field(const Json::Value& data);
    int update_order_platform_custom_field(const char* field_uuid, const Json::Value& data);
    int delete_order_platform_custom_field(const char* field_uuid);

    /** Read the separate /order-custom-user-fields collection. */
    int get_order_custom_fields_v5();

    /** POST v4 order filtering. Supply a JSON object with an object-valued
     * "filter" member. The body is preserved; optional limit/offset are
     * nonnegative integers in the query, with no inserted defaults. */
    int filter_orders(const Json::Value& data);
    int filter_orders(const Json::Value& data, const Json::Value& options);

    /** GET /api.v4/orders/changes.php. Optional last_known_ts is integer Unix
     * seconds. Other non-null scalar options are forwarded with URL encoding. */
    int get_order_updates();
    int get_order_updates(const Json::Value& options);

    /** \brief add order
    * \param new data as json object
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int add_order(Json::Value&);

    /** \brief add order to route
    * \param route_id
    * \param new data as json object
    * \param redirect
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int add_order_to_route(const char* route_id, Json::Value&, int redirect = 0);

    /** \brief get order by id
    * \param order_id
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_order(const char* order_id);

    /** \brief get all orders
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_all_orders();

    /** \brief remove order
    * \param redirect
    * \param request body as json object
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int remove_order(int, Json::Value&);

    /** \brief update order
    * \param redirect
    * \param request body as json object
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int update_order(int, Json::Value&);

    /** \brief get orders inserted on specified date
    * \param redirect
    * \param day added - string in format YYMMDD
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_orders(int, const char*);

    /** \brief get orders scheduled for specified date
    * \param redirect
    * \param day scheduled - string in format YYMMDD
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_scheduled_orders(int, const char*);

    /** \brief get orders with specified custom fields
    * \param fields - comma separated list of fields
    * \param offset
    * \param limit
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_custom_orders(const char* fields, int offset, int limit);

    /** \brief get orders which contain specified text in any field
    * \param query - text to search for in fields
    * \param offset
    * \param limit
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_orders_query(const char* fields, int offset, int limit);

    /** \brief get all activities
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_all_activities();

    /** \brief get activities belonging to one team
    * \param route id
    * \param team
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_team_activities(const char* route_id, const char* team = "true");

    /** \brief log custom activity
    * \param route id
    * \param activity type
    * \param custom message
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int log_custom_activity(const char* route_id, const char* activity_type,
                            const char* activity_message);

    /**
     * @brief get_activities_by_type
     * /param type of activity
     * @return
     */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_activities_by_type(const char* act_type);

    /** \brief Get the v4 activity feed without filters. */
    int get_activity_feed();

    /** Retrieve one page of account activities from the v5 activity feed. */
    int get_account_activities(int offset = 0, int limit = 30);

    /** Read the authenticated account profile. The returned object can include credentials. */
    int get_account_profile_v5();
    /** Read the capability object for the constructor's API key. */
    int get_member_capabilities_v4();
    /** Read the v5 authentication history configuration, including capability and preference groups. */
    int get_auth_history_config_v5();
    /** Read member configuration rows and their visibility flags for the constructor key. */
    int get_member_configuration_settings_v5();
    /** Read the account owner's preferred_units using the profile's root_member_id.
    * On success, unit contains the string from the owner record. On error, unit is unchanged.
    */
    int get_account_preferred_unit_v5(std::string& unit);

    /** Update account geofence settings with the supplied text values.
     * On success, get_raw_resp() contains the service response, which may be empty.
     */
    int update_account_geofence_settings(const std::string& type, const std::string& size,
                                         const std::string& time_on_site);

    /** \brief Get the v4 activity feed with query filters.
    * \param filters An object, left unchanged. String filters: route_id,
    * activity_type, device_id, team (e.g. "true"), activity_message. Integer
    * filters: member_id, start, end, limit and offset; pagination is non-negative.
    * Additional non-null scalar query fields are passed through using the SDK's
    * query encoding. Nulls, objects and arrays return ERR_PARAM_TP.
    * The constructor's API key is used even when filters contains api_key.
    * \return 0 on success; ERR_SYNTAX for non-objects, ERR_PARAM_TP for invalid
    * known filter types, ERR_PARAM for negative pagination, or a request error.
    */
    int get_activity_feed(const Json::Value& filters);

    /** Read one OA activity event using a nonempty event identifier, encoded
    * as one path component.
    * Uses the constructor's API key. The server JSON is returned unchanged;
    * HTTP errors and malformed JSON return SDK errors.
    */
    int get_oa_activity_event(const char* event_id);

    /** Read the OA activity feed without filters. */
    int get_oa_activity_feed();

    /** List OA telematics connections. The optional object accepts integer
     * offset and limit. The full data-array envelope is available in get_json_resp().
     */
    int get_oa_telematics_connections(const Json::Value& pagination = Json::Value(Json::objectValue));

    /** Read one OA participant connection using its two nonempty directory IDs. */
    int get_oa_participant_telematics_connection(const std::string& participant_id, const std::string& connection_id);

    /** List OA API keys using an OA administrator's session token. -1 omits a pagination field. */
    int get_oa_api_keys(const std::string& auth_token, int offset = -1, int limit = -1);
    /** Create an OA API key for user_id using an OA administrator's session token. */
    int create_oa_api_key(const std::string& auth_token, const std::string& user_id);

    /** Deactivate the identified OA user by setting is_active to false.
     * Each method takes a nonempty user ID for its respective directory.
     */
    int deactivate_oa_user_admin(const std::string& admin_id);
    int deactivate_oa_user_affiliate(const std::string& affiliate_id);
    int deactivate_oa_participant(const std::string& participant_id);
    int deactivate_oa_user_vendor(const std::string& vendor_id);

    /** List system algorithms at the OA /api/v1/algos/ endpoint.
     * Uses the nonempty constructor API key in the query. Preserves the full
     * JSON object with its data array and applies strict HTTP/JSON errors.
     */
    int get_oa_system_algos();
    /** Download an OA member analysis report (csv, xls or pdf). Use get_raw_resp() for its bytes. */
    int download_oa_analysis_report(Json::Int64 member_id, Json::Int64 from_ts, Json::Int64 trim_ts,
                                    const std::string& format);
    /** Download a comparison for an analyzed route (csv or xls). */
    int download_oa_routes_comparison_report(const std::string& analyzed_route_id, const std::string& format);
    /** Submit an OA vehicle trace and read the returned stops array. */
    int detect_oa_stops(const Json::Value& trace_data);

    /** Read grouped OA statistics for a timestamp range. Each result preserves the data array. */
    int get_oa_gps_track_statistics(Json::Int64 from_ts, Json::Int64 trim_ts,
        const Json::Value& filters = Json::Value(Json::objectValue));
    int get_oa_analysis_session_statistics(Json::Int64 from_ts, Json::Int64 trim_ts,
        const Json::Value& filters = Json::Value(Json::objectValue));
    int get_oa_depot_detection_statistics(Json::Int64 from_ts, Json::Int64 trim_ts,
        const Json::Value& filters = Json::Value(Json::objectValue));
    int get_oa_route_creation_statistics(Json::Int64 from_ts, Json::Int64 trim_ts,
        const Json::Value& filters = Json::Value(Json::objectValue));
    int get_oa_route_destination_statistics(Json::Int64 from_ts, Json::Int64 trim_ts,
        const Json::Value& filters = Json::Value(Json::objectValue));
    int get_oa_stop_detection_statistics(Json::Int64 from_ts, Json::Int64 trim_ts,
        const Json::Value& filters = Json::Value(Json::objectValue));
    int get_oa_telematics_connection_statistics(Json::Int64 from_ts, Json::Int64 trim_ts,
        const Json::Value& filters = Json::Value(Json::objectValue));

    /** Read OA analysis monitoring rows with integer pagination and timestamp bounds. */
    int get_oa_analysis_monitoring(Json::Int64 start, Json::Int64 length, Json::Int64 ts_from, Json::Int64 ts_to);
    /** Read an OA analysis report or summary. Options are integer show_* flags.
     * Member and original-route summaries also accept from_ts and trim_ts.
     */
    int get_oa_analysis_report(const std::string& report_id, const Json::Value& options = Json::Value(Json::objectValue));
    int get_oa_member_analysis_summary(Json::Int64 member_id, const Json::Value& options = Json::Value(Json::objectValue));
    int get_oa_original_route_analysis_summary(const std::string& original_route_id,
                                              const Json::Value& options = Json::Value(Json::objectValue));
    int get_oa_analyzed_route_summary(const std::string& analyzed_route_id,
                                      const Json::Value& options = Json::Value(Json::objectValue));

    /** Request one OA participant or telematics connection page using the required
     * multipart fields start (zero-based), length and draw. The JSON reply
     * contains a data array and may include draw, recordsTotal and recordsFiltered.
     */
    int draw_oa_plain_participants(Json::Int64 start, Json::Int64 length, Json::Int64 draw);
    int draw_oa_telematics_connections(Json::Int64 start, Json::Int64 length, Json::Int64 draw);

    /** Create OA report settings with the caller's JSON object. */
    int create_oa_report_settings(const Json::Value& settings);
    /** Read or delete settings for one OA user using the constructor API key. */
    int get_oa_report_settings(const std::string& user_id);
    int delete_oa_report_settings(const std::string& user_id);

    /** List OA depots for a nonempty string member ID. Empty algo_id omits
     * the optional algorithm filter. Uses the constructor API key in the query.
     * Preserves the full object/data-array response and nested metadata.
     */
    int get_oa_depots(const std::string& member_id, const std::string& algo_id = "");

    /** Read one OA depot using a nonempty ID encoded as one path component.
     * Preserves the full object/data-object response and metadata.
     */
    int get_oa_depot(const std::string& depot_id);

    /** List OA member devices with optional documented search, integer time and
    * pagination filters. The all-members collection also accepts member_id.
    * An empty search string is omitted. Preserves the complete data-array
    * envelope and any metadata without fetching further pages.
    */
    int get_oa_user_member_devices(const Json::Value& filters = Json::Value(Json::objectValue));

    /** List devices for one integer member ID, with the same optional filters
    * except member_id. The constructor API key is used in the query.
    */
    int get_oa_member_devices(Json::Int64 member_id, const Json::Value& filters = Json::Value(Json::objectValue));

    /** Read one OA device with optional integer offset and timestamp bounds.
     * Preserves the complete response object with its data array.
     */
    int get_oa_member_device(const std::string& device_id, const Json::Value& filters = Json::Value(Json::objectValue));

    /** Read a device track as a complete JSON array. The nonempty device ID is
    * encoded as one path component; no timestamp filters or follow-up calls are added.
    */
    int get_oa_member_device_track(const std::string& device_id);

    /** Read one OA device stop. Both nonempty strings are encoded as separate
     * path components. Preserves the complete response object with its data object.
     */
    int get_oa_member_device_stop(const std::string& device_id, const std::string& stop_timestamp);

    /** Read one depot territory page from the separate apps-host endpoint.
    * The signed 64-bit page is passed through without a local range limit.
    * Preserves uncharacterized response bytes in
    * get_raw_resp(); get_json_resp() stays null. Success means HTTP 2xx,
    * not a decoded application status. No further pages or links are fetched.
    */
    int get_depot_territory(Json::Int64 page);

    /** Create a legacy depot territory with caller-supplied multipart text. A null stores
     * pointer omits the field. Read the response bytes with get_raw_resp() and the HTTP
     * status and final header block with get_json_resp()["status"] and ["headers"].
     */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int create_depot_territory(const std::string& vendors, const std::string* stores = nullptr);

    /** Read planned, actual or combined data from the OA route-data proxy.
     * Planned data uses a route ID; actual/combined use an analyzed-route ID.
     * IDs must be nonempty and are encoded as one path component. Complete
     * objects and raw replies are retained; returned links are not fetched.
     */
    int get_oa_route_data(const std::string& route_id);
    int get_oa_actual_route_data(const std::string& analyzed_route_id);
    int get_oa_combined_route_data(const std::string& analyzed_route_id);

    /** List detected routes for an integer member ID. timestamps must contain
     * integer timestamp_from and timestamp_to. Uses the constructor query key
     * and preserves the full response object with its data array.
     */
    int get_oa_detected_routes(const Json::Value& member_id, const Json::Value& timestamps);
    /** Read a detected route using its nonempty internal ID as one encoded path
     * component. The published example uses a text ID. Timestamps are optional;
     * when supplied, timestamp_from and timestamp_to must be JSON integers.
     */
    int get_oa_detected_route(const Json::Value& member_id, const std::string& internal_route_id);
    int get_oa_detected_route(const Json::Value& member_id, const std::string& internal_route_id,
                              const Json::Value& timestamps);

    /** Read the OA activity feed with an unchanged filter object.
    * Supported filters: integer from_ts and trim_ts (Unix seconds), nonnegative
    * integer offset and limit, string type, and boolean hidden. Unknown filters
    * are rejected; api_key is always replaced by the constructor's key.
    * The response is the server JSON, including its data and metadata fields.
    * This read does not change event visibility or fetch additional pages.
    */
    int get_oa_activity_feed(const Json::Value& filters);

    /** \brief Log a message to the v4 activity feed.
    * \param route_id The route associated with the activity.
    * \param activity_type Activity type; use "user_message" for a custom message.
    * \param activity_message Message text, sent in the JSON body.
    * \return 0 on success, ERR_PARAM for null arguments, or a request error.
    */
    int log_activity(const char* route_id, const char* activity_type,
                     const char* activity_message);

    /** \brief Get schedule calendar data, optionally filtered.
    * String filters: date_from_string and date_to_string (YYYY-MM-DD).
    * Integer filters: member_id and timezone_offset_minutes (sent as supplied).
    * Boolean filters: orders, ab and routes_count.
    * Additional non-null scalar filters are passed through; input is unchanged.
    */
    int get_schedule_calendar();
    int get_schedule_calendar(const Json::Value& filters);

    /** \brief Update a recurring schedule using an object body.
    * \param schedule_uid Nonempty schedule identifier, encoded as one path segment.
    * \param data Schedule fields, left unchanged. For example name, timezone,
    * schedule (a JSON string), and schedule_blacklist (an array of date strings).
    */
    int update_schedule(const char* schedule_uid, const Json::Value& data);

    /** \brief List recurring route schedules without pagination. */
    int get_route_schedules();

    /** Create a recurring master route or attach a schedule to a route.
     * Sends an unchanged JSON object; the service validates the supplied fields.
     * Master creation requires status=true. Route schedule creation retains its
     * data array envelope. No schedule defaults, retries or polling are added.
     */
    int create_master_route(const Json::Value& data);
    int create_route_schedule(const Json::Value& data);
    /** List or create recurring schedule definitions. Responses include the data array. */
    int get_schedules();
    int create_schedule(const Json::Value& data);
    /** Delete one schedule. Set with_routes explicitly to also delete its associated routes. */
    int delete_schedule(const char* schedule_uid, bool with_routes = false);
    /** Read generated route copies using route_id, schedule_id and route_date in a JSON object. */
    int get_scheduled_route_copies(const Json::Value& selection);
    /** Check whether a route is a scheduled copy. Returns zero for either
     * boolean answer; read get_json_resp()["status"] for true/false. IDs are
     * nonempty and encoded as one path component. Malformed replies are errors.
     */
    int check_scheduled_route_copy(const char* route_id);

    /** Read one recurring schedule or the schedule attached to a route. */
    int get_schedule(const char* schedule_uid);
    int get_route_schedule(const char* route_id);

    /** Preview a route schedule between nonempty start/end date strings
     * (YYYY-MM-DD). The service validates the date range.
     */
    int get_route_schedule_preview(const char* route_id, const char* start, const char* end);

    /** Replace a route's schedule through /route-schedules/replace/{route_id}.
     * The JSON object is sent unchanged, including its schedule representation.
     * These four new operations use strict HTTP/JSON error handling.
     */
    int replace_route_schedule(const char* route_id, const Json::Value& data);

    /** \brief Update a route's recurring schedule using an object body.
    * \param route_id Nonempty route identifier, encoded as one path segment.
    * \param data Fields such as schedule_uid, member_id and vehicle_id; unchanged.
    */
    int update_route_schedule(const char* route_id, const Json::Value& data);

    /** \brief Delete the recurring schedule associated with a nonempty route ID. The route is kept. */
    int delete_route_schedule(const char* route_id);

    /** \brief Delete a route's recurring schedule. The route is kept.
    * \deprecated Use delete_route_schedule, which sends the same request.
    * On success get_json_resp() holds the delete_route_schedule response,
    * {"status": true}, instead of the response of the former /items request.
    * \param route_id Nonempty route identifier, encoded as one path segment.
    */
    ROUTE4ME_DEPRECATED_METHOD("delete_route_schedule")
    int delete_route_schedule_items(const char* route_id);

    /** \brief get all users
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int get_users();

    /** Read one page from the v4 member directory. Both parameters must be nonnegative. */
    int get_users_page_v4(int limit, int offset);
    /** Read the account's v4 driver directory as a JSON array. */
    int get_drivers_v4();

    /** Read the v4 member record identified by the supplied nonempty member_id. */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_user_v4(const std::string& member_id);

    /** List v5 team users. The service's JSON response is available through get_json_resp(). */
    int get_team_users();

    /** Create a v5 team user from an unchanged JSON object. Field validation belongs to the service. */
    int create_team_user(const Json::Value& data);

    /** Read one v5 team user. Supply the user ID as a nonempty string, encoded as one path segment. */
    int get_team_user(const char* user_id);

    /** Patch one v5 team user with an unchanged JSON object. */
    int update_team_user(const char* user_id, const Json::Value& data);

    /** Set driver skills through the existing v5 team-user PATCH.
     * skills must be a nonempty JSON array of strings. Joins them with commas
     * into custom_data.driver_skills; does not read or append existing skills.
     */
    int add_driver_skills(const char* user_id, const Json::Value& skills);

    /** Delete one v5 team user by its nonempty ID. */
    int delete_team_user(const char* user_id);

    /** Insert a nonempty array of team-user JSON objects in one request.
     * Preserves each object and array order. Optional conflicts is fail, overwrite
     * or skip; nullptr omits it. Read the service JSON with get_json_resp().
     * Uses /team/bulk-insert with constructor API-key query authentication.
     */
    int bulk_create_team_users(const Json::Value& users, const char* conflicts = nullptr);

    /** Register an account with URL-encoded string form fields (wire names).
     * Missing format defaults to json; other formats are rejected. No terms,
     * password confirmation or plan is supplied automatically. Query options
     * include string plan and integer member_type; the constructor key wins.
     * Success requires boolean status=true; full response remains available.
     */
    int register_account(const Json::Value& fields);
    int register_account(const Json::Value& fields, const Json::Value& options);

    /** Register for a webinar with URL-encoded string form fields.
     * Required wire names: email_address, first_name, last_name, phone_number,
     * company_name, member_id and webiinar_date (the documented spelling).
     * Success requires boolean status=true. No request is retried.
     */
    int register_for_webinar(const Json::Value& fields);

    /** \brief authentification of user
     * \param - structure with user credentials
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int authenticate_user(const Member* member);

    /** Log in to OA using email and password. The response contains the user and token. */
    int login_oa_user(const std::string& email, const std::string& password);
    /** Log out of OA with an optional complete Cookie header value for this request. */
    int logout_oa_user(std::string session_cookie = {});

    /** \brief CRUD operations for member record
     * \param - Json structure with data to be added, edited or deleted
     * \param - http method to apply for this data
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int modify_member(Json::Value& value, ReqType method);

    /** \brief Purchase user license
     * \param - Json structure with user data
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int purchase_user_license(Json::Value& body);

    /** Submit a user license purchase receipt once. Read the service reply with get_raw_resp(). */
    int submit_user_license_purchase(const Json::Value& purchase);

    /** \brief Purchase device license
     * \param - Json structure with device data
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int purchase_device_license(Json::Value& body);

    /** Submit a device ID and type to the license verification service.
     * Read the service's JSON response with get_json_resp().
     */
    int verify_device_license(const char* device_id, const char* device_type);

    /**
     * \brief asset_tracking
     * \param id
     * \return \c 0 if the response was successfully received, \c error code if an error occurred.
     */
    int asset_tracking(const char* id);

    /** Find an asset route with the constructor API key and a nonempty query.
     * get_raw_resp() holds the response bytes. An empty 2xx response succeeds.
     */
    int find_asset_route_raw(const std::string& query);

    /**
     * \brief get_device_location
     * \param route_id
     * \param start_date
     * \param end_date
     * \param period
     * \param format
     * \return \c 0 if the response was successfully received, \c error code if an error occurred.
     */
    int get_device_location(const char* route_id, int start_date, int end_date,
                            const char* period, bool last_position = false, const char* format = "json");

    /** Read device history as JSON. Requires a nonempty string route_id.
     * Optional filters: integer member_id/start_date/end_date, string time_period,
     * boolean last_position. format may be omitted or "json". Filters are unchanged.
     * The constructor's API key is used; read the response with get_json_resp().
     */
    int get_device_location_history(const Json::Value& filters);

    /** Read device history without parsing or rewriting the response bytes.
     * Accepts the history filters above and optional format json/xml/csv/txt.
     * Omitted format and optional filters stay omitted. An empty 2xx body succeeds.
     * Read get_raw_resp(); get_json_resp() is null after a raw request.
     */
    int get_device_location_history_raw(const Json::Value& filters);

    /** Read v5 /gps using the request documented by the official cURL example.
     * Sends a nonempty vehicle_id and format=json with the constructor API key.
     * The cited example supplies no response envelope: any valid JSON value
     * is retained, including scalar or null roots. HTTP, JSON and API error checks
     * still apply. This is separate from /gps/tracking and tracking-history export.
     */
    int get_device_tracking_history_v5(const std::string& vehicle_id);

    /** Export tracking history using a scalar query object. The original file
     * bytes are available in get_raw_resp(), including when format is JSON.
     */
    int export_tracking_history_v5(const Json::Value& filters);

    /** Read all user locations, preserving the service's JSON response. */
    int get_user_locations();

    /** Read account locations once and select positions with this exact route ID.
     * matches receives an independent array of member records with matching tracking
     * positions. Member arrays keep their order and keyed members use lexical order.
     * On error matches is null. The response getters retain the unfiltered reply.
     */
    int get_user_locations_for_route(const char* route_id, Json::Value& matches);

    /** Search user locations by a nonempty member ID, name or email query. */
    int search_user_locations(const char* query);

    /** \brief List the telematics vendor catalog. */
    int get_telematics_vendors();

    /** \brief Retrieve a telematics catalog vendor by its nonempty identifier. */
    int get_telematics_vendor(const char* vendor_id);

    /** \brief Search the telematics vendor catalog with query filters.
    * \param filters A JSON object, left unchanged. String filters include s
    * (search text), country, size and feature. is_integrated accepts bool or
    * integer 0/1; page and per_page accept nonnegative integers. Other non-null
    * scalar query fields are forwarded; empty strings are omitted.
    * The constructor's API key is always used.
    * \return 0 on success, otherwise a validation or request error.
    */
    int search_telematics_vendors(const Json::Value& filters);

    /** \brief Retrieve catalog vendors for comparison, including their features.
    * \param vendor_ids Nonempty comma-delimited vendor identifiers.
    * The unmodified server JSON is available through get_json_resp().
    */
    int compare_telematics_vendors(const char* vendor_ids);

    /** \brief List vendors through the separate Route4Me OA endpoint. */
    int get_oa_vendors();

    /** List OA vendor users visible to the administrator or affiliate. */
    int get_oa_user_vendors();

    /** List active OA vendor users visible to the administrator or affiliate. */
    int get_oa_active_user_vendors();

    /** Retrieve one OA vendor user by its nonempty directory ID. */
    int get_oa_user_vendor(const std::string& vendor_id);

    /** List OA administrators, list active administrators, or read one by its directory ID. */
    int get_oa_user_admins();
    int get_oa_active_user_admins();
    int get_oa_user_admin(const std::string& admin_id);

    /** List OA affiliates, optionally limiting the count (-1 omits the limit). */
    int get_oa_user_affiliates(Json::Int64 limit = -1);
    int get_oa_active_user_affiliates();
    int get_oa_user_affiliate(const std::string& affiliate_id);

    /** List plain OA participants. Set either pagination argument to -1 to omit it. */
    int get_oa_plain_participants(Json::Int64 offset = -1, Json::Int64 limit = -1);
    int get_oa_inactive_participants();
    int get_oa_participant(const std::string& participant_id);

    /**
     * \brief Batch geocoding
     * \param addresses
     * \param format
     * \return \c 0 if the response was successfully received, \c error code if an error occurred.
     */
    int batch_geocoding(const char* addresses, const char* format);

    /** Geocode one nonempty address through GET /api/address.php, requesting
     * detailed JSON. The constructor key is sent in the query; no retries or
     * result-shape conversions are performed. This is separate from rapid
     * street-data lookups and batch geocoding.
     */
    int geocode_address(const char* address);

    /** Get suggestions for address text. Choose whether to include address-book entries and orders. */
    int autocomplete_address(const std::string& address, bool include_address_book, bool include_orders);

    /** Read the distance between two addresses. Access the service's text reply with get_raw_resp(). */
    int calculate_distance(const std::string& start, const std::string& end);

    /**
     * \brief Reverse geocoding
     * \param addresses
     * \param format
     * \return \c 0 if the response was successfully received, \c error code if an error occurred.
     */
    int reverse_geocoding(const char* addresses, const char* format);

    /**
     * \brief Get one street data
     * \param seqno = street sequential number in streets list
     * \return \c 0 if the response was successfully received, \c error code if an error occurred.
     */
    int get_street_address(int seqno);

    /**
     * \brief Get rapid street data for a postal code, optionally filtered by house number.
     * \param data Postal code and optional house number.
     * \param offset First result. A negative offset omits pagination.
     * \param limit Number of results to request when supplying an offset.
     * \return \c 0 if the response was successfully received, \c error code if an error occurred.
     */
    int get_street_address(const AddressData& data, int offset = -1, int limit = -1);

    /**
     * \brief Get rapid street data with optional pagination.
     * \param limit Number of results to request when supplying an offset.
     * \param offset First result. A negative offset omits pagination.
     * \return \c 0 if the response was successfully received, \c error code if an error occurred.
     */
    int get_all_streets(int limit = -1, int offset = -1);

    /**
     * \brief Get sub-users
     * \return \c 0 if the response was successfully received, \c error code if an error occurred.
     */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_subusers();

    /** Create or update an OA participant or vendor user using a JSON object.
     * Updates take the opaque OA user ID. Each method sends the supplied fields
     * and exposes the complete response through get_json_resp().
     */
    int create_oa_participant(const Json::Value& fields);
    int update_oa_participant(const std::string& participant_id, const Json::Value& fields);
    /** Register an OA participant using the client's API key and the supplied JSON fields. */
    int register_oa_participant(const Json::Value& fields);
    int create_oa_user_vendor(const Json::Value& fields);
    int update_oa_user_vendor(const std::string& vendor_id, const Json::Value& fields);

    /** Create an OA administrator using the supplied JSON fields. */
    int create_oa_user_admin(const Json::Value& fields);
    /** Update an OA administrator or affiliate using the user's directory ID. */
    int update_oa_user_admin(const std::string& admin_id, const Json::Value& fields);
    int update_oa_user_affiliate(const std::string& affiliate_id, const Json::Value& fields);

    /** Create a v4 member with a JSON object of member fields. */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int create_user_v4(const Json::Value& member);
    /** Update a v4 member. The JSON object must include member_id. */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int update_user_v4(const Json::Value& member);
    /** Delete one v4 member. Accepts a positive integer or a nonempty string ID. */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int delete_user_v4(const Json::Value& member_id);

    /**
     * \brief Validate session
     * \param session id
     * \param member id
     * \param format
     * \return \c 0 if the response was successfully received, \c error code if an error occurred.
     */
    int validate_session(const char* session_id, const char* member_id, const char* format = "json");
    /** Expire the supplied member session and read the JSON reply through get_json_resp(). */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int expire_member_session(const std::string& session_guid, const std::string& user_id);

    /** \brief Get configuration data
     * \param key - get all configuration data if NULL
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int get_config(const char* key = NULL);

    /** \brief CRUD operations for configuration settings
     * \param - Json structure with data to be added, edited or deleted
     * \param - http method to apply for this data
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int modify_config(Json::Value& value, ReqType method);

    /** \brief Get vehicles
     * \param - offset
     * \param - limit
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_vehicles(int offset, int limit);

    /** Read one page from the legacy modules vehicle collection. The optional
     * integer query fields are page and perPage. Read the complete response
     * object with get_json_resp() or its original bytes with get_raw_resp().
     */
    ROUTE4ME_DEPRECATED_ENDPOINT("2027-04-01")
    int get_vehicles_paginated_legacy(const Json::Value& options = Json::Value(Json::objectValue));

    /** Read v5 vehicles by state: active, all, pending or deleted.
     * An optional search_query filters the list. Read JSON with get_json_resp().
     */
    int get_vehicles_by_state(const char* state, const char* search_query = nullptr);

    /** Manage v5 vehicles. Create/update accept an unchanged JSON object.
     * IDs must be nonempty and are encoded as one path component.
     * These operations, including DELETE, expect a JSON response.
     */
    int create_vehicle_v5(const Json::Value& data);
    int get_vehicle_v5(const char* vehicle_id);
    int update_vehicle_v5(const char* vehicle_id, const Json::Value& data);
    int delete_vehicle_v5(const char* vehicle_id);

    /** Read one v5 page without inserting pagination defaults or fetching more pages.
     * Options include numeric page/per_page, string show/search_query, and
     * order_by arrays of [field, direction] string pairs. Other non-null scalar
     * options are forwarded. Caller data is unchanged; constructor API key wins.
     */
    int get_vehicles_paginated_v5();
    int get_vehicles_paginated_v5(const Json::Value& options);

    /** Read the v5 vehicle/profile information for a nonempty license plate. */
    int get_vehicle_profile_by_license_plate(const char* license_plate);

    /** Read a v5 vehicle track. The nonempty ID is encoded as one path component.
     * Options include string start/end dates; other non-null scalar options are
     * forwarded without changing the caller. Empty strings are omitted and
     * booleans use 1/0. The constructor API key wins.
     */
    int get_vehicle_track_v5(const char* vehicle_id);
    int get_vehicle_track_v5(const char* vehicle_id, const Json::Value& options);

    /** Read the latest v5 vehicle locations. An empty list requests all locations.
     * Each supplied vehicle ID must be nonempty. The response contains a data array.
     */
    int get_latest_vehicle_locations_v5(const std::vector<std::string>& vehicle_ids = {});

    /** Search v5 vehicles with an unchanged JSON object containing vehicle_ids,
     * lat and lng. The service validates fields; the response is a vehicle array.
     */
    int search_vehicles_v5(const Json::Value& data);

    /** Temporarily assign a v5 vehicle using an unchanged JSON object.
     * Fields normally include assigned_member_id, expires_at, a vehicle ID or
     * license plate, and optional force-assignment. The service validates fields.
     * The response is the server's assignment array, without a job envelope.
     */
    int assign_vehicle_v5(const Json::Value& data);
    /** Execute a vehicle order using an unchanged JSON object containing
     * vehicle_id, lat and lng. Returns the server JSON, including order_id.
     * Both operations use constructor API-key query authentication and report
     * HTTP, empty-body, JSON and API errors without polling or retrying.
     */
    int execute_vehicle_order_v5(const Json::Value& data);

    /** Submit an asynchronous v5 lifecycle action for explicit vehicle IDs.
     * IDs must be a nonempty JSON array of nonempty strings, left unchanged.
     * Read the job envelope {status, jobId, location, data} with get_json_resp().
     */
    int bulk_activate_vehicles(const Json::Value& vehicle_ids);
    int bulk_deactivate_vehicles(const Json::Value& vehicle_ids);
    int bulk_restore_vehicles(const Json::Value& vehicle_ids);
    int bulk_delete_vehicles(const Json::Value& vehicle_ids);

    /** Submit a nonempty array of vehicle objects, each with a nonempty string
     * vehicle_id, as {vehicles: [...]}. All supplied fields are preserved.
     * The response uses the lifecycle job envelope described above.
     */
    int bulk_update_vehicles(const Json::Value& vehicles);

    /** Read a v5 vehicle job using a nonempty ID encoded as one path component.
     * Returns the job envelope; does not follow Location or poll automatically.
     */
    int get_vehicle_job_status(const char* job_id);
    int get_vehicle_job_result(const char* job_id);

    /** \brief Create a v5 vehicle profile.
    * \param data Profile fields as a JSON object, sent without changing the caller's data.
    * \return 0 on success; ERR_PARAM_TP for a non-object, or a request error.
    */
    int create_vehicle_profile(const Json::Value& data);

    /** \brief List v5 vehicle profiles using the server's default pagination. */
    int get_vehicle_profiles();

    /** \brief List v5 vehicle profiles with query options.
    * \param filters A JSON object of non-null scalar query fields, left unchanged.
    * Options such as with_pagination, page and per_page are forwarded as supplied;
    * names are not aliased and no pagination defaults are inserted.
    * Empty string values are omitted by the shared query encoder.
    * The constructor's API key is used even when filters contains api_key.
    * \return 0 on success; ERR_SYNTAX for a non-object, ERR_PARAM_TP for arrays,
    * objects or null option values, or a request error.
    */
    int get_vehicle_profiles(const Json::Value& filters);

    /** \brief Get a v5 vehicle profile by a nonempty identifier, encoded as one URL path component. */
    int get_vehicle_profile(const char* profile_id);

    /** \brief Delete a v5 vehicle profile by a nonempty identifier, encoded as one URL path component. */
    int delete_vehicle_profile(const char* profile_id);

    /** \brief Update a v5 vehicle profile using PATCH.
    * \param profile_id Nonempty profile identifier, encoded as one URL path component.
    * \param data A JSON object of fields to update, left unchanged.
    * \return 0 on success; ERR_PARAM for a missing identifier, ERR_PARAM_TP for a
    * non-object body, or a request error.
    */
    int update_vehicle_profile(const char* profile_id, const Json::Value& data);

    /** Create a capacity profile from an unchanged JSON object. Capacity profiles
     * use /vehicle-capacity-profiles, separately from commercial vehicle profiles.
     */
    int create_vehicle_capacity_profile(const Json::Value& data);

    /** List capacity profiles using server pagination defaults. */
    int get_vehicle_capacity_profiles();

    /** List capacity profiles with explicit scalar query options, left unchanged.
     * Names are sent as provided (for example page and per_page); no pagination
     * aliases or defaults are added. filters accepts a JSON-encoded string;
     * nested arrays/objects and nulls are rejected.
     * The constructor API key overrides an options.api_key value.
     */
    int get_vehicle_capacity_profiles(const Json::Value& options);

    /** Get or delete a capacity profile by a nonempty, URL-encoded ID. */
    int get_vehicle_capacity_profile(const char* profile_id);
    int delete_vehicle_capacity_profile(const char* profile_id);

    /** PATCH an unchanged JSON object to the capacity profile identified by ID. */
    int update_vehicle_capacity_profile(const char* profile_id, const Json::Value& data);

    /** \brief Register a member with the v4 telematics gateway using the constructor's API key. */
    int register_telematics_member(Json::Int64 member_id);
    /** Register a vendor account on the production telematics gateway using the constructor API key. */
    int register_telematics_vendor_account(Json::Int64 member_id, bool is_virtual);

    /** \brief List v4 connections using a nonempty gateway API token. */
    int get_telematics_connections(const char* api_token);

    /** Read one page of v5 connections with the constructor API key.
     * A nonempty connection token filters the page. The response is a JSON array.
     */
    int get_telematics_connections_v5(Json::Int64 page = 1, int per_page = 10,
                                     const char* connection_token = nullptr);

    /** \brief List connections at production-api-telematics.route4me.com/api/connections.
    * Uses a nonempty gateway API token; this is separate from the v4 connection endpoint.
    */
    int get_telematics_gateway_connections(const char* api_token);

    /** Read one production gateway connection. A successful JSON null means no connection was found. */
    int get_telematics_gateway_connection(const char* api_token, const char* connection_token);

    /** Read vehicle information with the telematics API token. Lists and tracks
     * return arrays, and the individual vehicle read returns an object.
     */
    int get_telematics_info_vehicles(const char* api_token);
    int get_telematics_info_vehicle(const char* api_token, const char* vehicle_id);
    int get_telematics_info_vehicle_track(const char* api_token, const char* vehicle_id);

    /** Read a connection's vehicles or locations from the production gateway.
     * Both arguments must be nonempty; the connection token is encoded as one
     * path segment. Only api_token is sent in the query, without a constructor
     * API key. The complete JSON array remains available through get_json_resp().
     */
    int get_telematics_connection_vehicles(const char* api_token, const char* connection_token);
    int get_telematics_vehicle_locations(const char* api_token, const char* connection_token);

    /** Request a vehicle resync using the gateway's documented GET operation.
     * Success requires an object with string status="OK"; this acknowledges the
     * request, without polling for completion or retrying. The full reply is kept.
     */
    int resync_telematics_vehicles(const char* api_token, const char* connection_token);

    /** Read one page of production gateway errors with the telematics token.
     * Page numbering starts at one. get_json_resp() includes data and pagination fields.
     */
    int get_telematics_errors(const char* api_token, int page, int limit);

    /** \brief Get a v4 connection using nonempty gateway API and connection tokens. */
    int get_telematics_connection(const char* api_token, const char* connection_token);

    /** Create an OA participant's connection with the supplied JSON fields.
     * A body api_key belongs to the connection. The constructor key authenticates the request.
     */
    int create_oa_participant_telematics_connection(const std::string& participant_id, const Json::Value& fields);

    /** Set the name of an existing OA participant connection. */
    int rename_oa_participant_telematics_connection(const std::string& participant_id,
                                                   const std::string& connection_id, const std::string& name);

    /** Delete the specified OA participant connection. The success reply contains null data. */
    int delete_oa_participant_telematics_connection(const std::string& participant_id, const std::string& connection_id);

    /** \brief Create a v4 connection with an unchanged JSON object of vendor credentials.
    * The nonempty api_token is sent in the query; the constructor's API key is not used.
    */
    int create_telematics_connection(const char* api_token, const Json::Value& data);

    /** \brief Update a v4 connection with an unchanged JSON object of vendor credentials. */
    int update_telematics_connection(const char* api_token, const char* connection_token,
                                    const Json::Value& data);

    /** \brief Delete a v4 connection using nonempty gateway API and connection tokens. */
    int delete_telematics_connection(const char* api_token, const char* connection_token);

    /** \brief Get gateway vendor connection information using a nonempty API token.
    * This is separate from the public vendor catalog and uses /api.v4/telematics/vendors.php.
    */
    int get_telematics_vendors_info(const char* api_token);

    /** \brief Synchronize pending vehicle telematics data using the constructor's API key.
    * Sends the supplied JSON object unchanged to /modules/api/v5.0/vehicles/sync/pending.
    * Supply vehicle_alias, r4m_telematics_gateway_connection_id and
    * r4m_telematics_gateway_vehicle_id along with any other vehicle fields.
    */
    int sync_pending_telematics_data(const Json::Value& data);

    /** \brief Preview file
     * \param - id
     * \param - format - "json" by default
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int preview_file(const char* id, const char* format = "json");

    /** \brief Upload file
     * \param - id
    * \return \c 0 if the response was successfully received, \c error code if an error occurred.
    */
    int upload_file(const char* file_name, const char* format = "json");

    /** Upload a file to the v5 team service. The second overload includes the
     * supplied tags string, even when empty. The response is JSON text or an object.
     */
    int upload_team_file(const std::string& file_path);
    int upload_team_file(const std::string& file_path, const std::string& tags);

    int upload_geocoding(const char* id);

    /** Upload an array of address rows for batch geocoding in temporary storage. */
    int upload_geocoding_addresses(const Json::Value& rows);

    /** Persist previously geocoded temporary addresses to the address book.
     * Supply the nonempty temporary optimization problem ID as a string.
     * Success requires a JSON response with boolean status=true; this does not
     * upload or geocode addresses, retry, or poll. Response details remain available. */
    int save_geocoded_addresses(const char* optimization_problem_id);

    /** Mark or clear a member's visit at a route address. */
    int mark_address_visited(const char* route_id, const char* address_id, bool visited, int member_id);

    /** Mark or clear a member's departure from a route address. */
    int mark_address_departed(const char* route_id, const char* address_id, bool departed, int member_id);

    /** PUT /actions/address/update_address_visited.php with a member ID.
     * Success requires a JSON object with boolean status=true. A false status
     * returns ERR_API; missing or invalid status returns ERR_JSON. The server
     * response remains available. Existing destination status methods are unchanged.
     */
    int mark_address_visited_action(const char* route_id, const char* address_id, bool visited,
                                    Json::Int64 member_id);
    /** Mark the address visited using PUT /api/route/mark_address_visited.php.
     * A positive member ID selects the member. Zero omits it. Success requires
     * an HTTP 200 response with Boolean status true.
     */
    int mark_address_visited_put(const char* route_id, const char* address_id, Json::Int64 member_id = 0);
    /** GET /api/route/mark_address_departed.php. The three-argument overload
     * omits member_id; the other sends the explicit full-width member ID.
     * Uses the same response rules as mark_address_visited_action.
     */
    int mark_address_departed_get(const char* route_id, const char* address_id, bool departed);
    int mark_address_departed_get(const char* route_id, const char* address_id, bool departed,
                                  Json::Int64 member_id);
    /** GET /actions/address/update_address_visited.php. Returns the integer
     * affected-address count in get_json_resp(). A nonnegative count, including
     * zero, succeeds; an invalid or negative count returns ERR_JSON.
     * The three-argument overload omits member_id.
     */
    int mark_address_visited_get(const char* route_id, const char* address_id, bool visited);
    int mark_address_visited_get(const char* route_id, const char* address_id, bool visited,
                                 Json::Int64 member_id);

    /** Update the detected visit flag on a v4 route destination. */
    int mark_address_detected_visited(const char* route_id, const char* destination_id, bool visited);
    /** Update the detected departure flag on a v4 route destination. */
    int mark_address_detected_departed(const char* route_id, const char* destination_id, bool departed);

protected:
    bool validate(const Json::Value& v, const CRoute4Me::key2tp *p = 0, int n = 0, const char **required = 0, int rn = 0);
    bool request(CRoute4Me::ReqType method, const char *url, Json::Value& props, Json::Value& content);

private:
    bool request_with_optimization_addresses(ReqType method, const char* url, Json::Value& props,
                                            Json::Value& content, const Json::Value* addresses);
    enum class VehicleInfoRead { list, vehicle, track };
    int request_telematics_info(VehicleInfoRead operation, const char* api_token, const char* vehicle_id);
    int request_telematics_gateway_vehicles(const char* api_token, const char* connection_token,
                                            const char* suffix);
    int request_location_read_v5(const char* suffix, const Json::Value& options,
                                 bool array_response = false);
    int request_location_type_v5(ReqType method, const char* location_type_id,
                                 const Json::Value& data, bool collection = false);
    int request_facility_v5(ReqType method, const char* facility_id,
                            const Json::Value& data, bool collection = false);
    int request_customer_v5(ReqType method, const char* customer_id, const Json::Value& data);
    enum class DriverReviewOperation { create, read, list, update, replace, settings, member_settings, upload_settings };
    int request_driver_review_v5(DriverReviewOperation operation, const char* id,
                                  const Json::Value& data, const Json::Value& options = Json::Value(Json::objectValue));
    int post_registration_form(const char* url, Json::Value& query, const Json::Value& fields);
    /** @deprecated 2027-04-01. Transport for the legacy route rename and export actions. */
    int request_legacy_route_form(bool raw_export, const Json::Value& fields);
    int request_team_user(ReqType method, const char* user_id, const Json::Value& data);
    int post_team_file(const std::string& file_path, const std::string* tags);
    int request_route_status(ReqType method, const char* route_id, const char* suffix,
                             const Json::Value& data, const Json::Value& options);
    int request_route_collection_v5(ReqType method, const char* path,
                                     const Json::Value& data, const Json::Value& options);
    int request_route_filter_lookup(bool lookup, const Json::Value& data);
    /** @deprecated 2027-04-01. Transport for member writes through /api.v4/user.php. */
    int write_user_v4(ReqType method, const Json::Value& member);
    int deactivate_oa_directory_user(const char* directory, const std::string& user_id);
    int write_oa_directory_user(const char* directory, const std::string* id, Json::Value fields);
    int write_oa_participant_connection(ReqType method, const std::string& participant_id,
                                        const std::string* connection_id, Json::Value fields);
    int send_oa_account_write(ReqType method, const std::string& url, Json::Value& fields);
    int request_address_book_group_item_v4(ReqType method, const char* group_id, const Json::Value& data);
    int request_vehicle_capacity_profile(ReqType method, const char* profile_id, const Json::Value& data);
    int request_order_custom_user_field(ReqType method, const Json::Value& data);
    int request_orders_v5(ReqType method, const char* path, const char* field_uuid, const Json::Value& data);
    int request_order_batch_v5(ReqType method, const char* action, const Json::Value& data);
    int request_order_batch_v5(ReqType method, const char* action, Json::Value&& body);
    bool validate_batch_order_ids(const Json::Value& ids);
    int check_order_batch_status(bool allow_success = false);
    int request_order_query_v4(ReqType method, const char* url, const Json::Value& options, const Json::Value& data);
    int request_address_book_ids_v5(ReqType method, const char* operation, const Json::Value& address_ids);
    bool validate_address_book_ids_v5(const Json::Value& address_ids);
    int submit_address_book_export_v5(const char* operation, const Json::Value& data);
    int get_address_book_query_v5(const char* path, const Json::Value& options);
    int post_address_book_query_v5(const char* path, const Json::Value& options);
    int request_telematics_connection(ReqType method, const char* api_token, const char* connection_token,
                                     const Json::Value& data, bool single_connection);
    int set_member_destination_flag(const char* endpoint, const char* route_id, const char* address_id,
                                    const char* field, bool value, int member_id);
    int set_detected_destination_flag(const char* route_id, const char* destination_id,
                                      const char* field, bool value);
    int request_account_object(const char* endpoint, const char* shape_error);
    int request_custom_note_types_v5(ReqType method, const Json::Value& definition);
    int request_custom_note_types(ReqType method, const char* url, const Json::Value& definition);
    /** @deprecated 2027-04-01. Dispatches the v4 note custom-type operations. */
    int request_custom_note_types_v4(ReqType method, const Json::Value& definition);
    enum class NoteOperation { create, bulk_create, get, update, erase, by_route, by_destination, types, create_type };
    enum class DestinationQuery { item, label, by_order, columns, fields, list, sequence, edit_columns };
    int request_destination_query_v5(DestinationQuery operation, const std::string& selector, const Json::Value& data);
    int request_route_destination_write_v5(ReqType method, const char* destination_id, const Json::Value& data);
    int request_note_v5(NoteOperation operation, const char* id, const Json::Value& data,
                        const Json::Value& options = Json::Value(Json::objectValue));
    int request_schedule_item(ReqType method, const char* endpoint, const char* id,
                              const Json::Value& data);
    int request_recurring_schedule(ReqType method, const char* endpoint, const char* id,
                                    const Json::Value& data, const Json::Value& options,
                                    const char* suffix = "");
    int request_vehicle_profile(ReqType method, const char* profile_id, const Json::Value& data);
    int request_optimization_profile_v5(ReqType method, const char* profile_id,
                                        const Json::Value& data, const char* collection_path = nullptr);
    int request_optimization_profile_entities_v5(const char* path, const Json::Value& data);
    int get_oa_grouped_statistics(const char* resource, Json::Int64 from_ts, Json::Int64 trim_ts,
                                  const Json::Value& filters, std::initializer_list<const char*> extra_fields = {});
    int request_pod_workflow(ReqType method, const std::string* workflow_guid, const Json::Value& values);
    int get_automatic_territories_job(const char* operation, const char* job_id);
    int download_oa_analysis(const std::string* route_id, const std::string& format, Json::Value& query);
    enum class FormValue { text, file };
    int put_depot_form(const char* resource, const std::string& id, const Json::Value& fields,
                       std::initializer_list<const char*> allowed_fields, const char* required_field = nullptr);
    enum class DepotReply { object, array, file, deleted };
    int request_depot_service(const char* path, const std::string* id, bool use_key, DepotReply shape,
                              const std::string& page = "");
    struct FormField { const char *name; const char *value; FormValue kind = FormValue::text; };
    enum class JsonResponseMode { normal, strict, job, raw, job_status, destination_count, empty_204, json_value, dictionary, report_download, strict_200, strict_no_redirect, optional_json, json_value_200, raw_receipt };
    int read_user_locations(JsonResponseMode mode);
    int check_destination_status();
    int request_route_custom_data_v5(ReqType method, const char* route_id, const Json::Value& data,
                                      const char* collection_path = nullptr);
    int set_destination_status(ReqType method, const char* endpoint, const char* route_id,
                               const char* address_id, const char* field, bool value,
                               const Json::Value& member_id, JsonResponseMode mode);
    int post_form(const char *url, Json::Value& props, std::initializer_list<FormField> fields);
    int post_form(const char *url, Json::Value& props, std::initializer_list<FormField> fields,
                  JsonResponseMode mode);
    int post_form(const char *url, Json::Value& props, std::initializer_list<FormField> fields,
                  JsonResponseMode mode, bool suppress_verbose);
    int post_oa_draw_page(const char* url, Json::Int64 start, Json::Int64 length, Json::Int64 draw);
    int request_vehicle_lifecycle(const char* action, const Json::Value& vehicle_ids);
    int request_vehicle_v5(ReqType method, const char* vehicle_id, const Json::Value& data);
    int request_vehicle_job(const char* kind, const char* job_id);
    int request_device_history(const Json::Value& filters, bool raw);
    int get_address_book_job_v5(const char* job_id, JsonResponseMode mode);
    bool request_json(ReqType method, const char *url, Json::Value& props, Json::Value& content,
                      JsonResponseMode mode = JsonResponseMode::normal);
    int request_oa_api_keys(ReqType method, const std::string& auth_token, Json::Value& query, Json::Value& body);
    int request_oa_directory(const char* path, const std::string* id = nullptr,
                             Json::Int64 offset = -1, Json::Int64 limit = -1);
    int request_oa_depots(const std::string& depot_id, Json::Value& query);
    int request_oa_analysis_read(const char* path, const std::string* id, Json::Value& query,
                                 const Json::Value& options, bool allow_time_range);
    int add_oa_analysis_options(Json::Value& query, const Json::Value& options, bool allow_time_range);
    enum class OADeviceRead { all_devices, member_devices, track, device, stop };
    int request_oa_device_read(OADeviceRead operation, std::string identifier, const Json::Value& filters,
                               std::string stop_timestamp = {});
    int request_oa_route_data(const char* kind, const std::string& id);
    int request_oa_detected_routes(const Json::Value& member_id, const std::string& internal_route_id,
                                   const Json::Value& timestamps, bool single);
    int request_oa_report_settings(ReqType method, const std::string& user_id, Json::Value& body);
    int read_oa_connections(const std::string& url, Json::Value& query, Json::ValueType data_type);
    bool perform_request(ReqType method, const char *url, Json::Value& props, Json::Value& content,
                         curl_mime *form, curl_httppost *legacy_form, bool json_headers = false,
                         JsonResponseMode mode = JsonResponseMode::normal,
                         const std::string* encoded_form = nullptr);
    bool perform_request(ReqType method, const char *url, Json::Value& props, Json::Value& content,
                         curl_mime *form, curl_httppost *legacy_form, bool json_headers,
                         JsonResponseMode mode, const std::string* encoded_form, const char* sensitive_header);
    bool perform_request(ReqType method, const char *url, Json::Value& props, Json::Value& content,
                         curl_mime *form, curl_httppost *legacy_form, bool json_headers,
                         JsonResponseMode mode, const std::string* encoded_form, const char* sensitive_header,
                         const Json::Value* optimization_addresses);

public:
    static key2tp get_route_q_req[], set_gps_req[], get_route_address_req[],\
            get_address_notes_req[], get__multiple_routes_req[], update_route_req[], update_route_data_req[], \
            duplicate_route_req[], delete_route_req[], add_address_req[], add_address_notes_req[],\
            get_address_book_contact_req[];
    static const char *R4_API_HOST, *R4_SHOW_ROUTE_HOST, *R4_DUPLICATE_ROUTE_HOST, *R4_ROUTE_HOST, *R4_SET_GPS_HOST,
    *R4_ADDRESS_HOST, *R4_ADD_ROUTE_NOTES, *R4_ADDRESS_BOOK, *R5_ADDRESS_BOOK_GROUPS, *R4_AVOIDANCE_HOST, *R4_ORDER_HOST, *R4_ORDER_CUSTOM_FIELDS_HOST, *R4_ACTIVITIES, *R4_ACTIVITY_FEED, *R4_USERS,
    *R4_TERRITORY_HOST, *R5_TERRITORIES_HOST, *R5_AUTOMATIC_TERRITORIES_HOST,
    *SCHEDULE_CALENDAR_SERVICE, *R5_SCHEDULES_HOST, *R5_ROUTE_SCHEDULES_HOST,
    *AUTHENTICATION_SERVICE, *REGISTRATION_SERVICE, *TRACKING_SERVICE, *LOCATION_SERVICE,
    *MERGE_SERVICE, *SHARE_SERVICE, *ADDRESS_VISITED_SERVICE, *GEOCODER, *STREET_SERVICE, *USER_LICENSE_SERVICE,
    *DEVICE_LICENSE_SERVICE, *USER_SERVICE, *VALIDATE_SESSION, *CONFIG_SERVICE, *VEHICLES_SERVICE, *R5_VEHICLE_PROFILES_HOST, *R5_VEHICLE_CAPACITY_PROFILES_HOST,
    *TELEMATICS_VENDORS_HOST, *OA_VENDORS_HOST,
    *PREVIEW_SERVICE, *UPLOAD_SERVICE, *UPLOAD_GEOCODING,
    *TELEMATICS_REGISTER_HOST, *TELEMATICS_CONNECTIONS_HOST, *TELEMATICS_VENDORS_INFO_HOST,
    *R5_TELEMATICS_SYNC_HOST, *TELEMATICS_GATEWAY_CONNECTIONS_HOST;
    static const char *Driving, *Walking, *Trucking; // TravelMode
    static const char *MI, *KM; // DistanceUnit
    static const char *Highways, *Tolls, *MinimizeHighways, *MinimizeTolls, *None; // Avoid
    static const char *Distance, *Time, *TimeWithTraffic; // Optimize
    static const char *Web, *IPhone, *IPad, *AndroidPhone, *AndroidTablet; // DeviceType
    static const char *Csv, *Serialized, *Xml; // Format
    static const char *PathNone, *Points; // RoutePathOutput
	enum
	{
        ERR_HTTP = -1,
        ERR_PARAM = -2,
        ERR_SYNTAX = -3,
        ERR_PARAM_TP = -4,
        ERR_CURL = -5,
        ERR_CURL_RESP = -6,
        ERR_CURL_EMPTY = -7,
        ERR_JSON = -8,
        ERR_API = -9,

        OPTIMIZATION_STATE_INITIAL = 1,
        OPTIMIZATION_STATE_MATRIX_PROCESSING = 2,
        OPTIMIZATION_STATE_OPTIMIZING = 3,
        OPTIMIZATION_STATE_OPTIMIZED = 4,
        OPTIMIZATION_STATE_ERROR = 5,
        OPTIMIZATION_STATE_COMPUTING_DIRECTIONS = 6,

        ROUTE4ME_METRIC_EUCLIDEAN = 1,
        ROUTE4ME_METRIC_MANHATTAN = 2,
        ROUTE4ME_METRIC_GEODESIC = 3,
        ROUTE4ME_METRIC_MATRIX = 4,
        ROUTE4ME_METRIC_EXACT_2D = 5,

        TSP = 1,
        VRP = 2,
        CVRP_TW_SD = 3,
        CVRP_TW_MD = 4,
        TSP_TW = 5,
        TSP_TW_CR = 6,
        BBCVRP = 7
	};
private:
    template <class T> void append_url(std::string& url, T arg) const;
};

///////////////////////////////////////////////////////////////////////////////

/** \brief Rout4me address
*
*/
class CAddressArray
{
    friend class CRoute4Me;

protected:
    Json::Value m_list;
public:
    /** \brief Constructs an empty list of addresses
    *
    */
    CAddressArray();

    /** \brief Constructs a list of addresses by json array
    * \param addr_list An array of addresses
    */
    CAddressArray(const Json::Value& addr_list);

    /** \brief Append an address to the list by json object
    * \param value An json object that holds address fields
    * \return \c true if the address was successfully added, \c false if an error occurred.
    */
    bool add_address(const Json::Value& value);
};

#undef ROUTE4ME_DEPRECATED_ENDPOINT
#undef ROUTE4ME_DEPRECATED_METHOD
#endif
