#ifndef LUMI_LEXER_H
#define LUMI_LEXER_H

#include "lumi_token.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_lexer {
    const char* src;
    lumi_u32    len;
    lumi_u32    pos;
    lumi_u32    line;
    lumi_u32    col;
} lumi_lexer;

void lumi_lexer_init(lumi_lexer* lx, const char* src, lumi_u32 len);
int  lumi_lexer_next(lumi_lexer* lx, lumi_token* out);
int  lumi_lex_all(const char* src,
                  lumi_u32 len,
                  lumi_token* out_tokens,
                  lumi_u16 out_cap,
                  lumi_u16* out_count);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_LEXER_H */
