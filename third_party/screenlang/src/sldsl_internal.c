#include "sldsl_internal.h"

int sldsl_internal_sanity(void)
{
    if (SLDSL_NAME_SIZE < 8) return SLDSL_ERR;
    if (SLDSL_TEXT_SIZE < 16) return SLDSL_ERR;
    if (SLDSL_MAX_NODES < 1) return SLDSL_ERR;
    return SLDSL_OK;
}
