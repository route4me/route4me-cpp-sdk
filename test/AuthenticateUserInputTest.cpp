#include "CurlRequestCapture.h"

#include <route4me.h>

int main()
{
    CRoute4Me client("");
    if (client.authenticate_user(nullptr) != CRoute4Me::ERR_PARAM)
        return 1;
    if (client.get_err_code() != CRoute4Me::ERR_PARAM || client.get_err_msg().empty())
        return 1;
    return capturedRequest.url.empty() ? 0 : 1;
}
