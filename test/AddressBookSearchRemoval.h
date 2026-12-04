#pragma once

#include <set>
#include <route4me.h>

namespace address_book_example {
// Report each accepted chunk immediately so callers can retain its job receipt.
template<class OnAccepted>
int remove_id_chunks(CRoute4Me& sdk, const Json::Value& ids, Json::ArrayIndex chunkSize,
                     OnAccepted onAccepted)
{
    if (!ids.isArray())
        return CRoute4Me::ERR_PARAM_TP;
    if (chunkSize == 0)
        return CRoute4Me::ERR_PARAM;
    Json::ArrayIndex index = 0;
    for (auto it = ids.begin(); it != ids.end(); ++it, ++index) {
        if (it.index() != index || (it->type() != Json::intValue && it->type() != Json::uintValue))
            return CRoute4Me::ERR_PARAM_TP;
    }

    const auto total = ids.size();
    Json::ArrayIndex offset = 0;
    Json::Value chunk(Json::arrayValue);
    for (const auto& id : ids) {
        chunk.append(id);
        const auto count = chunk.size();
        if (count < chunkSize && offset + count < total)
            continue;
        const int result = sdk.remove_address_book_contacts_by_ids_v5(chunk);
        if (result != 0)
            return result;
        onAccepted(offset, count, sdk.get_json_resp());
        offset += count;
        chunk.clear();
    }
    return 0;
}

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
