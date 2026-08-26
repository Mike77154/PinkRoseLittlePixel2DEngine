#include "lexer.h"

#include <ctype.h>
#include <string.h>

static int gk_lexer_source_len(const char *text)
{
    return (int)strlen(text);
}

void gk_lexer_init(GK_Lexer *lexer, const char *source)
{
    lexer->source = source;
    lexer->length = gk_lexer_source_len(source);
    lexer->position = 0;
    lexer->line = 1;
    lexer->column = 1;
}

static int gk_lexer_peek(const GK_Lexer *lexer)
{
    if (lexer->position >= lexer->length)
    {
        return 0;
    }
    return lexer->source[lexer->position];
}

static int gk_lexer_peek_next(const GK_Lexer *lexer)
{
    if (lexer->position + 1 >= lexer->length)
    {
        return 0;
    }
    return lexer->source[lexer->position + 1];
}

static int gk_lexer_advance(GK_Lexer *lexer)
{
    int ch;
    if (lexer->position >= lexer->length)
    {
        return 0;
    }
    ch = lexer->source[lexer->position++];
    if (ch == '\n')
    {
        lexer->line += 1;
        lexer->column = 1;
    }
    else
    {
        lexer->column += 1;
    }
    return ch;
}

static void gk_make_token(GK_Lexer *lexer, GK_Token *token, GK_TokenKind kind, int start, int line, int col)
{
    token->kind = kind;
    token->text = lexer->source + start;
    token->length = lexer->position - start;
    token->line = line;
    token->column = col;
}

static int gk_is_ident_start(int ch)
{
    return isalpha((unsigned char)ch) || ch == '_' || ch == '-' || ch == '.';
}

static int gk_is_ident_continue(int ch)
{
    return isalnum((unsigned char)ch) || ch == '_' || ch == '-' || ch == '.' || ch == '/' || ch == '?' || ch == '*';
}

int gk_lexer_next(GK_Lexer *lexer, GK_Token *out_token, GK_Error *error)
{
    int ch;
    int next;
    int start;
    int line;
    int col;

    while (1)
    {
        ch = gk_lexer_peek(lexer);
        if (ch == ' ' || ch == '\t' || ch == '\r')
        {
            gk_lexer_advance(lexer);
            continue;
        }
        break;
    }

    start = lexer->position;
    line = lexer->line;
    col = lexer->column;
    ch = gk_lexer_peek(lexer);
    next = gk_lexer_peek_next(lexer);

    if (ch == 0)
    {
        out_token->kind = GK_TOKEN_EOF;
        out_token->text = lexer->source + lexer->position;
        out_token->length = 0;
        out_token->line = line;
        out_token->column = col;
        return GK_OK;
    }

    if (ch == '\n')
    {
        gk_lexer_advance(lexer);
        gk_make_token(lexer, out_token, GK_TOKEN_NEWLINE, start, line, col);
        return GK_OK;
    }

    if (ch == '#')
    {
        while (ch != 0 && ch != '\n')
        {
            gk_lexer_advance(lexer);
            ch = gk_lexer_peek(lexer);
        }
        gk_make_token(lexer, out_token, GK_TOKEN_COMMENT, start, line, col);
        return GK_OK;
    }

    switch (ch)
    {
        case '[': gk_lexer_advance(lexer); gk_make_token(lexer, out_token, GK_TOKEN_LBRACKET, start, line, col); return GK_OK;
        case ']': gk_lexer_advance(lexer); gk_make_token(lexer, out_token, GK_TOKEN_RBRACKET, start, line, col); return GK_OK;
        case '(': gk_lexer_advance(lexer); gk_make_token(lexer, out_token, GK_TOKEN_LPAREN, start, line, col); return GK_OK;
        case ')': gk_lexer_advance(lexer); gk_make_token(lexer, out_token, GK_TOKEN_RPAREN, start, line, col); return GK_OK;
        case ':': gk_lexer_advance(lexer); gk_make_token(lexer, out_token, GK_TOKEN_COLON, start, line, col); return GK_OK;
        case ',': gk_lexer_advance(lexer); gk_make_token(lexer, out_token, GK_TOKEN_COMMA, start, line, col); return GK_OK;
        case '@': gk_lexer_advance(lexer); gk_make_token(lexer, out_token, GK_TOKEN_AT, start, line, col); return GK_OK;
        case '=':
            gk_lexer_advance(lexer);
            if (next == '=')
            {
                gk_lexer_advance(lexer);
                gk_make_token(lexer, out_token, GK_TOKEN_EQEQ, start, line, col);
            }
            else
            {
                gk_make_token(lexer, out_token, GK_TOKEN_EQUALS, start, line, col);
            }
            return GK_OK;
        case '!':
            gk_lexer_advance(lexer);
            if (next == '=')
            {
                gk_lexer_advance(lexer);
                gk_make_token(lexer, out_token, GK_TOKEN_NEQ, start, line, col);
            }
            else
            {
                gk_make_token(lexer, out_token, GK_TOKEN_BANG, start, line, col);
            }
            return GK_OK;
        case '<':
            gk_lexer_advance(lexer);
            if (next == '=')
            {
                gk_lexer_advance(lexer);
                gk_make_token(lexer, out_token, GK_TOKEN_LTE, start, line, col);
            }
            else
            {
                gk_make_token(lexer, out_token, GK_TOKEN_LT, start, line, col);
            }
            return GK_OK;
        case '>':
            gk_lexer_advance(lexer);
            if (next == '=')
            {
                gk_lexer_advance(lexer);
                gk_make_token(lexer, out_token, GK_TOKEN_GTE, start, line, col);
            }
            else
            {
                gk_make_token(lexer, out_token, GK_TOKEN_GT, start, line, col);
            }
            return GK_OK;
        default:
            break;
    }

    if (ch == '"')
    {
        gk_lexer_advance(lexer);
        ch = gk_lexer_peek(lexer);
        while (ch != 0 && ch != '"')
        {
            if (ch == '\n')
            {
                gk_error_set(error, line, col, "unterminated string near %s%s", "", "");
                return GK_ERROR;
            }
            if (ch == '\\')
            {
                gk_lexer_advance(lexer);
                ch = gk_lexer_peek(lexer);
                if (ch == 0)
                {
                    break;
                }
            }
            gk_lexer_advance(lexer);
            ch = gk_lexer_peek(lexer);
        }
        if (gk_lexer_peek(lexer) != '"')
        {
            gk_error_set(error, line, col, "unterminated string near %s%s", "", "");
            return GK_ERROR;
        }
        gk_lexer_advance(lexer);
        gk_make_token(lexer, out_token, GK_TOKEN_STRING, start, line, col);
        return GK_OK;
    }

    if (isdigit((unsigned char)ch) || ((ch == '-' || ch == '+') && isdigit((unsigned char)next)))
    {
        gk_lexer_advance(lexer);
        ch = gk_lexer_peek(lexer);
        while (isdigit((unsigned char)ch))
        {
            gk_lexer_advance(lexer);
            ch = gk_lexer_peek(lexer);
        }
        gk_make_token(lexer, out_token, GK_TOKEN_NUMBER, start, line, col);
        return GK_OK;
    }

    if (gk_is_ident_start(ch))
    {
        gk_lexer_advance(lexer);
        ch = gk_lexer_peek(lexer);
        while (gk_is_ident_continue(ch))
        {
            gk_lexer_advance(lexer);
            ch = gk_lexer_peek(lexer);
        }
        gk_make_token(lexer, out_token, GK_TOKEN_IDENT, start, line, col);
        return GK_OK;
    }

    gk_lexer_advance(lexer);
    gk_make_token(lexer, out_token, GK_TOKEN_UNKNOWN, start, line, col);
    gk_error_set(error, line, col, "unknown character near %s%s", "", "");
    return GK_ERROR;
}

int gk_lex_all(const char *source, GK_TokenBuffer *buffer, GK_Error *error)
{
    GK_Lexer lexer;
    GK_Token token;
    int rc;

    gk_lexer_init(&lexer, source);
    buffer->count = 0;

    while (1)
    {
        if (buffer->count >= GK_MAX_TOKENS)
        {
            gk_error_set(error, lexer.line, lexer.column, "token buffer overflow near %s%s", "", "");
            return GK_ERROR;
        }
        rc = gk_lexer_next(&lexer, &token, error);
        if (rc != GK_OK)
        {
            return rc;
        }
        buffer->tokens[buffer->count++] = token;
        if (token.kind == GK_TOKEN_EOF)
        {
            break;
        }
    }
    return GK_OK;
}
