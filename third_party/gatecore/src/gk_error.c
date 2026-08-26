#include "gk_error.h"
#include "gk_common.h"

void gk_error_clear(GK_Error *error)
{
    if (error == 0) return;
    error->code = GK_STATUS_OK;
    gk_copy_text(error->message, sizeof(error->message), "");
}

void gk_error_set(GK_Error *error, int code, const char *message)
{
    if (error == 0) return;
    error->code = code;
    gk_copy_text(error->message, sizeof(error->message), message);
}
