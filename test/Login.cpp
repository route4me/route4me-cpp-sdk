#include <cstdlib>
#include <iostream>
#include <string_view>
#include <route4me.h>

int main(int argc, char** argv)
{
    if (argc != 2 || std::string_view(argv[1]) != "authenticate") {
        std::cout << "Usage: Login authenticate\n"
                     "Set ROUTE4ME_API_KEY, ROUTE4ME_MEMBER_EMAIL and ROUTE4ME_MEMBER_PASSWORD.\n";
        return argc == 1 ? 0 : 1;
    }
    const char* key = std::getenv("ROUTE4ME_API_KEY");
    const char* email = std::getenv("ROUTE4ME_MEMBER_EMAIL");
    const char* password = std::getenv("ROUTE4ME_MEMBER_PASSWORD");
    if (!key || !*key || !email || !*email || !password || !*password) {
        std::cerr << "Member email, password and API key are required.\n";
        return 1;
    }
    Member member;
    member.email = email;
    member.password1 = password;
    member.format = "json";
    CRoute4Me::init();
    int result;
    {
        CRoute4Me client(key);
        result = client.authenticate_user(&member);
        if (result == 0)
            std::cout << "Authentication request completed.\n";
        else
            std::cerr << "Authentication request failed with SDK error " << result << '\n';
    }
    CRoute4Me::cleanup();
    return result == 0 ? 0 : 1;
}
