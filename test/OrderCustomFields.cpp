#include <charconv>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

static int usage(int result)
{
    std::cout << "Usage: OrderCustomFields list | create FILE.json | update FILE.json | delete FIELD_ID\n"
              << "Set ROUTE4ME_API_KEY. Each invocation performs exactly one selected operation.\n";
    return result;
}

int main(int argc, char** argv)
{
    if (argc == 1)
        return usage(0);
    const std::string_view operation(argv[1]);
    if (!((operation == "list" && argc == 2) ||
          ((operation == "create" || operation == "update" || operation == "delete") && argc == 3)))
        return usage(2);

    Json::Value data;
    Json::Int64 fieldId = 0;
    if (operation == "delete") {
        const std::string_view input(argv[2]);
        const auto [end, error] = std::from_chars(input.data(), input.data() + input.size(), fieldId);
        if (error != std::errc() || end != input.data() + input.size() || fieldId <= 0) {
            std::cerr << "FIELD_ID must be a positive signed 64-bit integer\n";
            return 2;
        }
    } else if (operation == "create" || operation == "update") {
        std::ifstream input(argv[2]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "The input file must contain one unambiguous JSON object\n";
            return 2;
        }
        if (operation == "update") {
            const auto& id = data["order_custom_field_id"];
            if ((id.type() != Json::intValue && id.type() != Json::uintValue) ||
                !id.isInt64() || id.asInt64() <= 0) {
                std::cerr << "Update data must include a positive signed 64-bit order_custom_field_id\n";
                return 2;
            }
        }
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "ROUTE4ME_API_KEY is required\n";
        return 2;
    }

    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (operation == "list")
            result = sdk.get_order_custom_user_fields();
        else if (operation == "create")
            result = sdk.create_order_custom_user_field(data);
        else if (operation == "update")
            result = sdk.update_order_custom_user_field(data);
        else
            result = sdk.delete_order_custom_user_field(fieldId);
        if (result == 0)
            std::cout << sdk.get_json_resp().toStyledString();
        else
            std::cerr << "Order custom field request failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
