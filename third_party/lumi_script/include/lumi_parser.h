#ifndef LUMI_PARSER_H
#define LUMI_PARSER_H

#include "lumi_ast.h"
#include "lumi_lexer.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum lumi_parse_mode {
    LUMI_PARSE_FORGIVING = 0,
    LUMI_PARSE_STRICT = 1
} lumi_parse_mode;

typedef struct lumi_parser {
    const lumi_token* toks;
    lumi_u16          tok_count;
    lumi_u16          pos;
    lumi_ast*         ast;
    lumi_log_fn       log;
    void*             log_user;
    lumi_u8           mode;
    lumi_u16          warnings;
    lumi_u16          errors;
} lumi_parser;

void lumi_parser_init(lumi_parser* p,
                      const lumi_token* toks,
                      lumi_u16 tok_count,
                      lumi_ast* ast,
                      lumi_log_fn log,
                      void* log_user);
void lumi_parser_set_mode(lumi_parser* p, lumi_u8 mode);
int  lumi_parse(lumi_parser* p);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_PARSER_H */
