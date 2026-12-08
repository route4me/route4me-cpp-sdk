#include <charconv>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <route4me.h>

static void usage()
{
    std::cout << "Usage: Telematics register MEMBER_ID\n"
              << "       Telematics register-vendor MEMBER_ID true|false\n"
              << "       Telematics list|gateway-list|gateway-get|get|delete|vendors-info\n"
              << "       Telematics list-v5 [PAGE PER_PAGE]\n"
              << "       Telematics errors PAGE LIMIT\n"
              << "       Telematics info-vehicles | info-vehicle VEHICLE_ID | info-track VEHICLE_ID\n"
              << "       Telematics gateway-vehicles|gateway-locations|gateway-resync\n"
              << "       Telematics create|update|sync JSON_FILE\n"
              << "Register, register-vendor, list-v5 and sync use ROUTE4ME_API_KEY. Other modes use ROUTE4ME_TELEMATICS_API_TOKEN.\n"
              << "List-v5 can filter by ROUTE4ME_TELEMATICS_CONNECTION_TOKEN.\n"
              << "Get, gateway-get, update, delete and gateway vehicle modes also use ROUTE4ME_TELEMATICS_CONNECTION_TOKEN.\n"
              << "Register, register-vendor, create, update, delete, sync and gateway-resync change account data.\n";
}

template <typename Integer>
static bool positive_integer(std::string_view text, Integer& value)
{
    const char* end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, value);
    return parsed.ec == std::errc() && parsed.ptr == end && value > 0;
}

int main(int argc, char** argv)
{
    const std::string operation = argc > 1 ? argv[1] : "";
    const bool hasBody = operation == "create" || operation == "update" || operation == "sync";
    const bool gatewayVehicle = operation == "gateway-vehicles" || operation == "gateway-locations" || operation == "gateway-resync";
    const bool gatewayGet = operation == "gateway-get";
    const bool needsConnection = operation == "get" || gatewayGet || operation == "update" || operation == "delete" || gatewayVehicle;
    const bool registerVendor = operation == "register-vendor" && argc == 4 &&
        (std::string_view(argv[3]) == "true" || std::string_view(argv[3]) == "false");
    const bool listV5 = operation == "list-v5" && (argc == 2 || argc == 4);
    const bool needsKey = operation == "register" || registerVendor || operation == "sync" || listV5;
    const bool infoList = operation == "info-vehicles" && argc == 2;
    const bool infoItem = (operation == "info-vehicle" || operation == "info-track") && argc == 3 && *argv[2];
    if (!(((operation == "list" || operation == "gateway-list" || gatewayGet || operation == "get" || operation == "delete" || operation == "vendors-info" || gatewayVehicle) && argc == 2) ||
          ((operation == "register" || hasBody) && argc == 3) || (operation == "errors" && argc == 4) ||
          infoList || infoItem || registerVendor || listV5)) {
        usage();
        return argc == 1 ? 0 : 1;
    }

    const char* key = std::getenv("ROUTE4ME_API_KEY");
    const char* token = std::getenv("ROUTE4ME_TELEMATICS_API_TOKEN");
    const char* connection = std::getenv("ROUTE4ME_TELEMATICS_CONNECTION_TOKEN");
    if ((needsKey && (!key || !*key)) || (!needsKey && (!token || !*token)) ||
        (needsConnection && (!connection || !*connection))) {
        std::cerr << "Set the environment variables listed for this operation.\n";
        return 1;
    }
    Json::Int64 member = 0;
    Json::Int64 connectionPage = 1;
    int perPage = 10;
    int page = 0, limit = 0;
    if (operation == "errors" && (!positive_integer(argv[2], page) || !positive_integer(argv[3], limit))) {
        std::cerr << "PAGE and LIMIT must be positive integers.\n";
        return 1;
    }
    if (listV5 && argc == 4 && (!positive_integer(argv[2], connectionPage) ||
                                !positive_integer(argv[3], perPage) || perPage > 100)) {
        std::cerr << "PAGE must be a positive 64-bit integer and PER_PAGE must be 1 to 100.\n";
        return 1;
    }
    if (operation == "register" || registerVendor) {
        const std::string input(argv[2]);
        const auto parsed = std::from_chars(input.data(), input.data() + input.size(), member);
        if (parsed.ec != std::errc() || parsed.ptr != input.data() + input.size()) {
            std::cerr << "MEMBER_ID must be a signed 64-bit integer.\n";
            return 1;
        }
    }
    Json::Value data;
    if (hasBody) {
        std::ifstream input(argv[2]);
        Json::CharReaderBuilder reader;
        reader["failIfExtra"] = true;
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "The input file must contain one JSON object.\n";
            return 1;
        }
    }

    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key ? key : "");
        if (operation == "register")
            result = sdk.register_telematics_member(member);
        else if (registerVendor)
            result = sdk.register_telematics_vendor_account(member, std::string_view(argv[3]) == "true");
        else if (operation == "list")
            result = sdk.get_telematics_connections(token);
        else if (listV5)
            result = sdk.get_telematics_connections_v5(connectionPage, perPage, connection && *connection ? connection : nullptr);
        else if (operation == "gateway-list")
            result = sdk.get_telematics_gateway_connections(token);
        else if (gatewayGet)
            result = sdk.get_telematics_gateway_connection(token, connection);
        else if (infoList)
            result = sdk.get_telematics_info_vehicles(token);
        else if (operation == "info-vehicle")
            result = sdk.get_telematics_info_vehicle(token, argv[2]);
        else if (operation == "info-track")
            result = sdk.get_telematics_info_vehicle_track(token, argv[2]);
        else if (operation == "gateway-vehicles")
            result = sdk.get_telematics_connection_vehicles(token, connection);
        else if (operation == "gateway-locations")
            result = sdk.get_telematics_vehicle_locations(token, connection);
        else if (operation == "gateway-resync")
            result = sdk.resync_telematics_vehicles(token, connection);
        else if (operation == "errors")
            result = sdk.get_telematics_errors(token, page, limit);
        else if (operation == "get")
            result = sdk.get_telematics_connection(token, connection);
        else if (operation == "create")
            result = sdk.create_telematics_connection(token, data);
        else if (operation == "update")
            result = sdk.update_telematics_connection(token, connection, data);
        else if (operation == "delete")
            result = sdk.delete_telematics_connection(token, connection);
        else if (operation == "vendors-info")
            result = sdk.get_telematics_vendors_info(token);
        else
            result = sdk.sync_pending_telematics_data(data);

        // Gateway responses can contain credentials, so do not print their contents.
        if (result == 0 && operation == "errors")
            std::cout << sdk.get_json_resp()["data"].size() << " error records on page " << page << '\n';
        else if (result == 0 && listV5)
            std::cout << sdk.get_json_resp().size() << '\n';
        else if (result == 0 && gatewayGet)
            std::cout << (sdk.get_json_resp().isNull() ? "Connection not found.\n" : "Connection found.\n");
        else if (result == 0 && operation == "gateway-resync")
            std::cout << "Vehicle resync request acknowledged; completion was not polled.\n";
        else if (result == 0)
            std::cout << "Telematics request completed.\n";
        else
            std::cerr << "Telematics request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
