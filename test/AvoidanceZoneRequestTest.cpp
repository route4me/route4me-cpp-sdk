#include "CurlRequestCapture.h"

#include <iostream>
#include <route4me.h>

int main()
{
    CRoute4Me::init();
    bool v5Matches, v4Matches;
    {
        CRoute4Me client("test");
        client.get_avoidance_zones_v5();
        v5Matches = capturedRequest.method == "GET" && capturedRequest.payload.empty() &&
            capturedRequest.url == "https://wh.route4me.com/modules/api/v5.0/avoidance?api_key=test";

        client.get_avoidance_zones();
        v4Matches = capturedRequest.method == "GET" && capturedRequest.payload.empty() &&
            capturedRequest.url == "https://www.route4me.com/api.v4/avoidance.php?api_key=test";
    }
    CRoute4Me::cleanup();
    if (!v5Matches || !v4Matches) {
        std::cerr << "Expected separate v5 and v4 avoidance zone list requests.\n";
        return 1;
    }
    return 0;
}
