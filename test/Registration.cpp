#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

namespace {
bool readObject(const char* path, Json::Value& value)
{
    std::ifstream input(path);
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    return input && Json::parseFromStream(reader, input, &value, &errors) && value.isObject();
}
}

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool account = action == "account" && (argc == 3 || argc == 4);
    const bool webinar = action == "webinar" && argc == 3;
    if (!account && !webinar) {
        std::cout << "Usage: Registration account FORM.json [QUERY.json] | webinar FORM.json\n"
                  << "Each action submits one registration. Set ROUTE4ME_API_KEY for webinar; it is optional for account registration.\n";
        return argc == 1 ? 0 : 2;
    }
    Json::Value fields, options(Json::objectValue);
    if (!readObject(argv[2], fields) || (argc == 4 && !readObject(argv[3], options))) {
        std::cerr << "Supply unambiguous JSON objects in the input files\n";
        return 2;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (webinar && (!key || !*key)) {
        std::cerr << "ROUTE4ME_API_KEY is required for webinar registration\n";
        return 2;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key ? key : "");
        result = account ? sdk.register_account(fields, options) : sdk.register_for_webinar(fields);
        // Registration replies can contain credentials; never echo payloads or replies.
        if (result == 0) std::cout << "Registration succeeded\n";
        else std::cerr << "Registration failed: " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
