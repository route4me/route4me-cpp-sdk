#include <cstdlib>
#include <fstream>
#include <iostream>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::cout << "Usage: SubmitUserLicensePurchase PURCHASE.json\n";
        return argc == 1 ? 0 : 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to submit a purchase receipt.\n";
        return 1;
    }
    std::ifstream input(argv[1]);
    Json::Value purchase;
    Json::CharReaderBuilder reader;
    Json::CharReaderBuilder::strictMode(&reader.settings_);
    std::string errors;
    if (!input || !Json::parseFromStream(reader, input, &purchase, &errors) || !purchase.isObject()) {
        std::cerr << "Supply a file containing one purchase object.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        result = sdk.submit_user_license_purchase(purchase);
        if (result == 0)
            std::cout << "Purchase request submitted. Response bytes: " << sdk.get_raw_resp().size() << '\n';
        else
            std::cerr << "Purchase request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
