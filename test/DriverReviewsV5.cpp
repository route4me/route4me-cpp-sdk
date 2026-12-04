#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool list = action == "list" && (argc == 2 || argc == 3);
    const bool get = action == "get" && argc == 3;
    const bool create = action == "create" && argc == 3;
    const bool patch = action == "patch" && argc == 4;
    const bool put = action == "put" && argc == 4;
    const bool settings = action == "settings" && argc == 3;
    const bool member = action == "member-settings" && argc == 2;
    const bool upload = action == "upload-settings" && argc == 3;
    if (!list && !get && !create && !patch && !put && !settings && !member && !upload) {
        std::cout << "Usage: DriverReviewsV5 list [QUERY.json] | get REVIEW_ID | create BODY.json | patch REVIEW_ID BODY.json | put REVIEW_ID BODY.json | settings TRACKING_NUMBER | member-settings | upload-settings BODY.json\n"
                  << "Set ROUTE4ME_API_KEY. Create, patch, put and upload-settings change stored data.\n";
        return argc == 1 ? 0 : 2;
    }
    if ((get || patch || put || settings) && !*argv[2]) {
        std::cerr << "Supply a nonempty review ID or tracking number\n";
        return 2;
    }
    Json::Value data(Json::objectValue);
    if (create || patch || put || upload || (list && argc == 3)) {
        std::ifstream input(argv[patch || put ? 3 : 2]);
        Json::CharReaderBuilder reader;
        Json::CharReaderBuilder::strictMode(&reader.settings_);
        std::string errors;
        if (!input || !Json::parseFromStream(reader, input, &data, &errors) || !data.isObject()) {
            std::cerr << "Supply one JSON object\n";
            return 2;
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
        if (list) result = sdk.get_driver_reviews_v5(data);
        else if (get) result = sdk.get_driver_review_v5(argv[2]);
        else if (create) result = sdk.create_driver_review_v5(data);
        else if (patch) result = sdk.update_driver_review_v5(argv[2], data);
        else if (put) result = sdk.update_driver_review_put_v5(argv[2], data);
        else if (settings) result = sdk.get_driver_review_settings_v5(argv[2]);
        else if (member) result = sdk.get_driver_review_settings_by_member_v5();
        else result = sdk.upload_driver_review_settings_v5(data);
        if (result != 0) std::cerr << "Driver review request failed: " << result << '\n';
        else std::cout << sdk.get_json_resp().toStyledString();
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
