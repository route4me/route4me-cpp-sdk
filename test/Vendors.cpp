#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>

static int usage()
{
    std::cout << "Set ROUTE4ME_API_KEY and select one operation:\n"
              << "  Vendors list\n"
              << "  Vendors get VENDOR_ID\n"
              << "  Vendors search FILTERS_JSON_FILE\n"
              << "  Vendors compare ID1,ID2\n"
              << "  Vendors oa-list\n"
              << "  Vendors oa-user-list\n"
              << "  Vendors oa-user-active\n"
              << "  Vendors oa-user-get VENDOR_USER_ID\n";
    return 2;
}

int main(int argc, char** argv)
{
    const std::string operation = argc > 1 ? argv[1] : "";
    const bool directory_list = operation == "oa-user-list" || operation == "oa-user-active";
    const bool directory_item = operation == "oa-user-get";
    if (!(((operation == "list" || operation == "oa-list" || directory_list) && argc == 2) ||
          ((operation == "get" || operation == "search" || operation == "compare" || directory_item) && argc == 3)))
        return usage();
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "ROUTE4ME_API_KEY is required\n";
        return 2;
    }
    Json::Value filters;
    if (operation == "search") {
        std::ifstream input(argv[2]);
        Json::CharReaderBuilder reader;
        reader["failIfExtra"] = true;
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &filters, &errors) || !filters.isObject()) {
            std::cerr << "The filter file must contain one JSON object\n";
            return 2;
        }
    }

    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (operation == "list")
            result = sdk.get_telematics_vendors();
        else if (operation == "get")
            result = sdk.get_telematics_vendor(argv[2]);
        else if (operation == "search")
            result = sdk.search_telematics_vendors(filters);
        else if (operation == "compare")
            result = sdk.compare_telematics_vendors(argv[2]);
        else if (operation == "oa-user-list")
            result = sdk.get_oa_user_vendors();
        else if (operation == "oa-user-active")
            result = sdk.get_oa_active_user_vendors();
        else if (directory_item)
            result = sdk.get_oa_user_vendor(argv[2]);
        else
            result = sdk.get_oa_vendors();
        if (result != 0)
            std::cerr << "Vendor request failed: " << result << '\n';
        else if (directory_list)
            std::cout << "Vendor users returned: " << sdk.get_json_resp()["data"].size() << '\n';
        else if (directory_item)
            std::cout << "Vendor user retrieved\n";
        else
            std::cout << sdk.get_json_resp().toStyledString();
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
