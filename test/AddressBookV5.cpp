#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <route4me.h>
#include "AddressBookSearchRemoval.h"

static bool readJson(const char* path, Json::ValueType type, Json::Value& value)
{
    std::ifstream input(path);
    Json::CharReaderBuilder reader;
    reader["failIfExtra"] = true;
    std::string errors;
    if (input && Json::parseFromStream(reader, input, &value, &errors) && value.type() == type)
        return true;
    std::cerr << "Expected a JSON " << (type == Json::arrayValue ? "array" : "object") << " in " << path << '\n';
    return false;
}

struct JsonAction {
    const char* name;
    Json::ValueType type;
    int (CRoute4Me::*call)(const Json::Value&);
};

static const JsonAction actions[] = {
    {"get-many", Json::arrayValue, &CRoute4Me::get_address_book_contacts_by_ids_v5},
    {"create", Json::objectValue, &CRoute4Me::create_address_book_contact_v5},
    {"create-many", Json::arrayValue, &CRoute4Me::create_address_book_contacts_v5},
    {"delete-many", Json::arrayValue, &CRoute4Me::remove_address_book_contacts_by_ids_v5},
    {"delete-areas", Json::objectValue, &CRoute4Me::remove_address_book_contacts_by_areas_v5},
    {"search", Json::objectValue, &CRoute4Me::search_address_book_contacts_v5},
    {"search-body", Json::objectValue, &CRoute4Me::search_address_book_contacts_by_payload_v5},
    {"page", Json::objectValue, &CRoute4Me::get_address_book_page_v5},
    {"page-body", Json::objectValue, &CRoute4Me::get_address_book_page_by_payload_v5},
    {"clusters", Json::objectValue, &CRoute4Me::get_address_book_clusters_v5},
    {"clusters-body", Json::objectValue, &CRoute4Me::get_address_book_clusters_by_payload_v5}
};

int main(int argc, char** argv)
{
    const std::string action = argc > 1 ? argv[1] : "";
    const bool readById = action == "get" || action == "job-status" || action == "job-result";
    const JsonAction* fileAction = nullptr;
    for (const auto& entry : actions) {
        if (action == entry.name) {
            fileAction = &entry;
            break;
        }
    }
    const bool batchUpdate = action == "update-many" || action == "update-areas";
    const bool chunkedRemoval = action == "delete-chunked";
    const bool valid = ((readById || fileAction || chunkedRemoval || action == "delete-searched") && argc == 3) ||
                       ((action == "update" || batchUpdate) && argc == 4) ||
                       ((action == "depots" || action == "custom-fields") && argc == 2);
    if (!valid) {
        std::cout << "Usage: AddressBookV5 get ID | get-many IDS.json | update ID CONTACT.json |\n"
                  << "  create CONTACT.json | create-many CONTACTS.json | update-many IDS.json CHANGES.json |\n"
                  << "  update-areas FILTER.json CHANGES.json |\n"
                  << "  search-body OPTIONS.json | page OPTIONS.json | page-body OPTIONS.json |\n"
                  << "  clusters OPTIONS.json | clusters-body OPTIONS.json | custom-fields |\n"
                  << "  delete-many IDS.json | delete-chunked IDS.json | delete-areas FILTER.json | search FILTERS.json |\n"
                  << "  delete-searched FILTERS.json | depots | job-status JOB_ID | job-result JOB_ID\n"
                  << "search and delete-searched require explicit offset and positive limit.\n"
                  << "Set ROUTE4ME_API_KEY. Create, update and delete actions change stored contacts.\n"
                  << "HTTP 202 means the job was queued.\n";
        return argc == 1 ? 0 : 1;
    }
    if ((readById || action == "update") && !*argv[2]) {
        std::cerr << "Supply a nonempty ID.\n";
        return 1;
    }
    Json::Value data;
    Json::Value selection;
    if (chunkedRemoval) {
        if (!readJson(argv[2], Json::arrayValue, data))
            return 1;
    } else if (fileAction || action == "update" || action == "delete-searched") {
        if (!readJson(argv[argc - 1], fileAction ? fileAction->type : Json::objectValue, data))
            return 1;
    } else if (batchUpdate) {
        if (!readJson(argv[2], action == "update-many" ? Json::arrayValue : Json::objectValue, selection) ||
            !readJson(argv[3], Json::objectValue, data))
            return 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY to run this example.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        Json::ArrayIndex matches = 0;
        if (chunkedRemoval) {
            result = address_book_example::remove_id_chunks(sdk, data, 300,
                [](Json::ArrayIndex offset, Json::ArrayIndex count, const Json::Value& receipt) {
                    Json::Value record(Json::objectValue);
                    record["offset"] = offset;
                    record["count"] = count;
                    record["receipt"] = receipt;
                    std::cout << Json::FastWriter().write(record) << std::flush;
                });
        } else if (fileAction)
            result = (sdk.*fileAction->call)(data);
        else if (action == "get")
            result = sdk.get_address_book_contact_v5(argv[2]);
        else if (action == "depots")
            result = sdk.get_address_book_depots_v5();
        else if (action == "custom-fields")
            result = sdk.get_address_book_custom_fields_v5();
        else if (action == "job-status")
            result = sdk.get_address_book_job_status_v5(argv[2]);
        else if (action == "job-result")
            result = sdk.get_address_book_job_result_v5(argv[2]);
        else if (action == "update")
            result = sdk.update_address_book_contact_v5(argv[2], data);
        else if (action == "update-many")
            result = sdk.update_address_book_contacts_by_ids_v5(selection, data);
        else if (action == "update-areas")
            result = sdk.update_address_book_contacts_by_areas_v5(selection, data);
        else
            result = address_book_example::remove_searched_page(sdk, data, matches);
        if (result == 0 && action == "delete-searched" && matches == 0)
            std::cout << "No matching contacts on the selected page; no deletion submitted.\n";
        else if (result == 0 && !chunkedRemoval)
            std::cout << Json::StyledWriter().write(sdk.get_json_resp());
        else if (result != 0)
            std::cerr << "V5 address book request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
