#include <route4me.h>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char** argv)
{
    const std::string operation = argc > 1 ? argv[1] : "";
    if (argc != 3 || (operation != "upload" && operation != "preview" &&
                      operation != "geocode" && operation != "addresses")) {
        std::cout << "Usage: UploadFile upload FILE | preview UPLOAD_ID | geocode UPLOAD_ID | addresses ROWS_JSON_FILE\n";
        return argc == 1 ? 0 : 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to run this example.\n";
        return 1;
    }
    Json::Value rows;
    if (operation == "addresses") {
        std::ifstream input(argv[2]);
        Json::CharReaderBuilder reader;
        reader["failIfExtra"] = true;
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &rows, &errors) || !rows.isArray()) {
            std::cerr << "Expected a JSON file containing an array of addresses.\n";
            return 1;
        }
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me client(key);
        if (operation == "upload")
            result = client.upload_file(argv[2]);
        else if (operation == "preview")
            result = client.preview_file(argv[2]);
        else if (operation == "geocode")
            result = client.upload_geocoding(argv[2]);
        else
            result = client.upload_geocoding_addresses(rows);
        if (result == 0)
            std::cout << client.get_json_resp().toStyledString();
        else
            std::cerr << "SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
