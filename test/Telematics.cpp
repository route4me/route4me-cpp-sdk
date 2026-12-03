#include <charconv>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

static void usage()
{
    std::cout << "Usage: Telematics register MEMBER_ID\n"
              << "       Telematics list|gateway-list|get|delete|vendors-info\n"
              << "       Telematics create|update|sync JSON_FILE\n"
              << "Register and sync use ROUTE4ME_API_KEY. Other modes use ROUTE4ME_TELEMATICS_API_TOKEN.\n"
              << "Get, update and delete also use ROUTE4ME_TELEMATICS_CONNECTION_TOKEN.\n"
              << "Register, create, update, delete and sync change account data.\n";
}

int main(int argc, char** argv)
{
    const std::string operation = argc > 1 ? argv[1] : "";
    const bool hasBody = operation == "create" || operation == "update" || operation == "sync";
    const bool needsConnection = operation == "get" || operation == "update" || operation == "delete";
    const bool needsKey = operation == "register" || operation == "sync";
    if (!(((operation == "list" || operation == "gateway-list" || operation == "get" || operation == "delete" || operation == "vendors-info") && argc == 2) ||
          ((operation == "register" || hasBody) && argc == 3))) {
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
    if (operation == "register") {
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
        else if (operation == "list")
            result = sdk.get_telematics_connections(token);
        else if (operation == "gateway-list")
            result = sdk.get_telematics_gateway_connections(token);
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
        if (result == 0)
            std::cout << "Telematics request completed.\n";
        else
            std::cerr << "Telematics request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
