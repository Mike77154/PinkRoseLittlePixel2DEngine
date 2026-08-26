#ifndef VNGN_LEXER_H
#define VNGN_LEXER_H

#include "vngn_token.h"

int vngn_lex(const char *source, VngnToken *tokens, int max_tokens, int *out_count);
void vngn_dump_tokens(FILE *out, const VngnToken *tokens, int count);

#endif
