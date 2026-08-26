#include "sldsl_internal.h"

void sldsl_lexer_init(SlDslLexer *lexer, const char *source)
{
    if (lexer == 0) return;
    lexer->source = source;
    lexer->offset = 0;
    lexer->line = 1;
    lexer->column = 0;
}

static void lexer_advance(SlDslLexer *lexer)
{
    char c;
    if (lexer == 0 || lexer->source == 0) return;
    c = lexer->source[lexer->offset];
    if (c == '\0') return;
    ++lexer->offset;
    if (c == '\n') {
        ++lexer->line;
        lexer->column = 0;
    } else {
        ++lexer->column;
    }
}

static void lexer_copy_token_text(SlDslToken *token, const char *source, int start, int end)
{
    int n;
    n = end - start;
    if (n < 0) n = 0;
    sldsl_copy_len(token->text, SLDSL_TEXT_SIZE, source + start, n);
}

int sldsl_lexer_next(SlDslLexer *lexer, SlDslToken *token)
{
    const char *s;
    int start;
    int line;
    int col;
    char c;
    int quote;
    if (lexer == 0 || token == 0) return SLDSL_ERR;
    sldsl_token_clear(token);
    s = lexer->source;
    if (s == 0) {
        token->kind = SLDSL_TOK_END;
        return SLDSL_OK;
    }
    while (s[lexer->offset] == ' ' || s[lexer->offset] == '\t' || s[lexer->offset] == '\r' || s[lexer->offset] == '\f' || s[lexer->offset] == '\v') lexer_advance(lexer);
    if (s[lexer->offset] == '#') {
        while (s[lexer->offset] != '\0' && s[lexer->offset] != '\n') lexer_advance(lexer);
    }
    start = lexer->offset;
    line = lexer->line;
    col = lexer->column;
    c = s[lexer->offset];
    if (c == '\0') {
        token->kind = SLDSL_TOK_END;
        sldsl_span_set(&token->span, start, 0, line, col);
        return SLDSL_OK;
    }
    if (c == '\n') {
        lexer_advance(lexer);
        token->kind = SLDSL_TOK_EOL;
        sldsl_span_set(&token->span, start, 1, line, col);
        sldsl_copy(token->text, SLDSL_TEXT_SIZE, "\\n");
        return SLDSL_OK;
    }
    if (sldsl_ch_name_start((unsigned char)c)) {
        lexer_advance(lexer);
        while (sldsl_ch_name((unsigned char)s[lexer->offset])) lexer_advance(lexer);
        token->kind = SLDSL_TOK_NAME;
        sldsl_span_set(&token->span, start, lexer->offset - start, line, col);
        lexer_copy_token_text(token, s, start, lexer->offset);
        return SLDSL_OK;
    }
    if ((c >= '0' && c <= '9') || (c == '-' && s[lexer->offset + 1] >= '0' && s[lexer->offset + 1] <= '9')) {
        lexer_advance(lexer);
        while ((s[lexer->offset] >= '0' && s[lexer->offset] <= '9') || s[lexer->offset] == '.') lexer_advance(lexer);
        token->kind = SLDSL_TOK_NUMBER;
        sldsl_span_set(&token->span, start, lexer->offset - start, line, col);
        lexer_copy_token_text(token, s, start, lexer->offset);
        return SLDSL_OK;
    }
    if (c == '"' || c == '\'') {
        quote = c;
        lexer_advance(lexer);
        while (s[lexer->offset] != '\0') {
            c = s[lexer->offset];
            lexer_advance(lexer);
            if (c == '\\' && s[lexer->offset] != '\0') {
                lexer_advance(lexer);
                continue;
            }
            if (c == quote) break;
        }
        token->kind = SLDSL_TOK_TEXT;
        sldsl_span_set(&token->span, start, lexer->offset - start, line, col);
        lexer_copy_token_text(token, s, start, lexer->offset);
        return SLDSL_OK;
    }
    lexer_advance(lexer);
    if (c == ':') token->kind = SLDSL_TOK_COLON;
    else if (c == '=') token->kind = SLDSL_TOK_EQUAL;
    else if (c == '(') token->kind = SLDSL_TOK_LPAREN;
    else if (c == ')') token->kind = SLDSL_TOK_RPAREN;
    else token->kind = SLDSL_TOK_SYMBOL;
    sldsl_span_set(&token->span, start, 1, line, col);
    token->text[0] = c;
    token->text[1] = '\0';
    return SLDSL_OK;
}
