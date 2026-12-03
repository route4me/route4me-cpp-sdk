#pragma once

#include <set>
#include <route4me.h>

namespace address_book_example {
// Used by the explicit CLI action and its offline request regression.
inline int remove_searched_page(CRoute4Me& sdk, const Json::Value& filters, Json::ArrayIndex& matches)
{
    matches = 0;
    const int searched = sdk.search_address_book_contacts_v5(filters);
    if (searched != 0)
        return searched;
    const auto& response = sdk.get_json_resp();
    if (!response.isObject() || !response["results"].isArray())
        return CRoute4Me::ERR_JSON;
    const auto& rows = response["results"];
    if (static_cast<Json::UInt64>(rows.size()) > filters["limit"].asUInt64())
        return CRoute4Me::ERR_JSON;
    Json::Value ids(Json::arrayValue);
    std::set<Json::UInt64> unique;
    for (const auto& row : rows) {
        if (!row.isObject())
            return CRoute4Me::ERR_JSON;
        const auto& id = row["address_id"];
        if (!((id.type() == Json::intValue && id.asInt64() > 0) ||
              (id.type() == Json::uintValue && id.asUInt64() > 0)) ||
            !unique.insert(id.asUInt64()).second)
            return CRoute4Me::ERR_JSON;
        ids.append(id);
    }
    matches = rows.size();
    if (matches == 0)
        return 0;
    return sdk.remove_address_book_contacts_by_ids_v5(ids);
}
} // namespace address_book_example
