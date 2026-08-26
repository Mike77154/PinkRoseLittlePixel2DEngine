#include "transpiler.h"

#include <string.h>

int gk_transpiler_emit_c_stub(const GK_Ir *ir, char *out_text, int capacity, GK_Error *error)
{
    const char *text;
    int len;
    (void)ir;
    text = "/* generated TLPTL C stub: host bindings required */\n";
    len = (int)strlen(text);
    if (!out_text || capacity <= len)
    {
        gk_error_set(error, 0, 0, "transpiler output too small %s%s", "", "");
        return GK_ERROR;
    }
    strcpy(out_text, text);
    return GK_OK;
}
