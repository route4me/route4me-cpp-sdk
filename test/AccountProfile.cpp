#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    const std::string_view action = argc > 1 ? argv[1] : "";
    const bool expire = action == "expire-session" && argc == 3 && *argv[2];
    if (!expire && (argc != 2 || (action != "profile" && action != "owner-unit" &&
                      action != "capabilities" && action != "auth-history-config" && action != "settings"))) {
        std::cout << "Usage: AccountProfile profile | owner-unit | capabilities | auth-history-config | settings | expire-session USER_ID\n";
        return argc == 1 ? 0 : 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    if (!key || !*key) {
        std::cerr << "Set ROUTE4ME_API_KEY for this operation.\n";
        return 1;
    }
    const char* session = std::getenv("ROUTE4ME_SESSION_GUID");
    if (expire && (!session || !*session)) {
        std::cerr << "Set ROUTE4ME_SESSION_GUID to the session to expire.\n";
        return 1;
    }
    CRoute4Me::init();
    int result;
    {
        CRoute4Me sdk(key);
        if (expire) {
            result = sdk.expire_member_session(session, argv[2]);
            if (!result) std::cout << "Session expiry request completed.\n";
        } else if (action == "capabilities" || action == "auth-history-config") {
            result = action == "capabilities" ? sdk.get_member_capabilities_v4() : sdk.get_auth_history_config_v5();
            if (result == 0) {
                const auto& groups = sdk.get_json_resp();
                for (auto it = groups.begin(); it != groups.end(); ++it)
                    std::cout << it.name() << '\n';
            }
        } else if (action == "settings") {
            result = sdk.get_member_configuration_settings_v5();
            if (result == 0)
                std::cout << sdk.get_json_resp()["data"].size() << " member settings\n";
        } else if (action == "profile") {
            result = sdk.get_account_profile_v5();
            if (result == 0) {
                const auto& profile = sdk.get_json_resp();
                Json::Value summary(Json::objectValue);
                for (const char* field : {"member_id", "root_member_id", "preferred_units"})
                    if (profile.isMember(field))
                        summary[field] = profile[field];
                std::cout << summary.toStyledString();
            }
        } else {
            std::string unit;
            result = sdk.get_account_preferred_unit_v5(unit);
            if (result == 0)
                std::cout << unit << '\n';
        }
        if (result != 0)
            std::cerr << "Account request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
