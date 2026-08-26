#include "cpl_api.h"
#include "config.h"

const char *cpl_api_version(void)
{
    return config_version();
}
