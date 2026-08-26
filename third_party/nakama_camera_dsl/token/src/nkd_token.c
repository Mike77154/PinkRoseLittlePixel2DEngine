#include <string.h>
#include "nakama_camera_dsl/nakama_camera_dsl.h"

void nkd_token_clear(nkd_token *t)
{
    if (t == 0) {
        return;
    }
    memset(t, 0, sizeof(*t));
}

int nkd_token_is_block_end(const nkd_token *t)
{
    if (t == 0) {
        return 0;
    }
    return t->type == NKD_T_RBRACE || t->type == NKD_T_KW_END || t->type == NKD_T_EOF;
}

int nkd_token_is_statement_break(const nkd_token *t)
{
    if (t == 0) {
        return 0;
    }
    return t->type == NKD_T_NEWLINE || nkd_token_is_block_end(t);
}
