#ifndef CPL_TOKEN_H
#define CPL_TOKEN_H

#define CPL_MAX_TOKENS 4096

typedef enum TokenKind {
    TOK_EOF = 0,
    TOK_PROFILE,
    TOK_ON,
    TOK_STATE,
    TOK_RULES,
    TOK_TARGET,
    TOK_IDENT,
    TOK_PAREN_TEXT,
    TOK_COLON,
    TOK_EQUALS,
    TOK_VALUE_TEXT,
    TOK_PERFORM_EXECUTE,
    TOK_NEWLINE,
    TOK_INDENT,
    TOK_DEDENT
} TokenKind;

typedef struct Token {
    TokenKind kind;
    int sym;
    int line;
    int column;
} Token;

typedef struct TokenStream {
    Token items[CPL_MAX_TOKENS];
    int count;
} TokenStream;

const char *token_kind_name(TokenKind kind);

#endif
