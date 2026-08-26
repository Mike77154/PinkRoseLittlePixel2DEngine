#include "lexer.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define CPL_MAX_LINE 1024
#define CPL_MAX_INDENTS 64
#define CPL_MAX_TEXT 256

static int lexer_emit(TokenStream *out, TokenKind kind, int sym, int line, int column, char *error, size_t error_cap)
{
    if (out->count >= CPL_MAX_TOKENS) {
        sprintf(error, "token stream overflow at line %d", line);
        return 0;
    }
    out->items[out->count].kind = kind;
    out->items[out->count].sym = sym;
    out->items[out->count].line = line;
    out->items[out->count].column = column;
    ++out->count;
    (void)error_cap;
    return 1;
}

static int lexer_is_ident_start(int ch)
{
    return isalpha(ch) || ch == '_';
}

static int lexer_is_ident_char(int ch)
{
    return isalnum(ch) || ch == '_';
}

static TokenKind lexer_keyword_kind(const char *text)
{
    if (strcmp(text, "profile") == 0) {
        return TOK_PROFILE;
    }
    if (strcmp(text, "on") == 0) {
        return TOK_ON;
    }
    if (strcmp(text, "state") == 0) {
        return TOK_STATE;
    }
    if (strcmp(text, "rules") == 0) {
        return TOK_RULES;
    }
    if (strcmp(text, "target") == 0) {
        return TOK_TARGET;
    }
    return TOK_IDENT;
}

static void lexer_trim_right(char *text)
{
    int end;

    end = (int)strlen(text);
    while (end > 0 && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r')) {
        --end;
    }
    text[end] = '\0';
}

static int lexer_process_line(Lexer *lexer, const char *line_start, int line_length, int line_no, int *indent_stack, int *indent_count)
{
    char line[CPL_MAX_LINE];
    int i;
    int indent_spaces;
    int cursor;
    int column;
    int sym;

    if (line_length >= CPL_MAX_LINE) {
        sprintf(lexer->error, "line %d exceeds %d characters", line_no, CPL_MAX_LINE - 1);
        return 0;
    }

    if (line_length > 0) {
        memcpy(line, line_start, (size_t)line_length);
    }
    line[line_length] = '\0';

    indent_spaces = 0;
    cursor = 0;
    while (line[cursor] == ' ' || line[cursor] == '\t') {
        if (line[cursor] == '\t') {
            indent_spaces += 4;
        } else {
            ++indent_spaces;
        }
        ++cursor;
    }

    if (line[cursor] == '\0' || line[cursor] == '#') {
        return 1;
    }

    if (indent_spaces % 4 != 0) {
        sprintf(lexer->error, "line %d has non-4-space indentation", line_no);
        return 0;
    }

    if (indent_spaces > indent_stack[*indent_count - 1]) {
        if (*indent_count >= CPL_MAX_INDENTS) {
            sprintf(lexer->error, "indent stack overflow at line %d", line_no);
            return 0;
        }
        indent_stack[*indent_count] = indent_spaces;
        ++(*indent_count);
        if (!lexer_emit(lexer->out, TOK_INDENT, 0, line_no, 1, lexer->error, sizeof(lexer->error))) {
            return 0;
        }
    } else {
        while (*indent_count > 1 && indent_spaces < indent_stack[*indent_count - 1]) {
            --(*indent_count);
            if (!lexer_emit(lexer->out, TOK_DEDENT, 0, line_no, 1, lexer->error, sizeof(lexer->error))) {
                return 0;
            }
        }
        if (indent_spaces != indent_stack[*indent_count - 1]) {
            sprintf(lexer->error, "line %d dedents to invalid level", line_no);
            return 0;
        }
    }

    while (line[cursor] != '\0') {
        while (line[cursor] == ' ' || line[cursor] == '\t') {
            ++cursor;
        }

        column = cursor + 1;
        if (line[cursor] == '\0' || line[cursor] == '#') {
            break;
        }

        if (strncmp(line + cursor, "_perform:execute_", 17) == 0) {
            if (!lexer_emit(lexer->out, TOK_PERFORM_EXECUTE, 0, line_no, column, lexer->error, sizeof(lexer->error))) {
                return 0;
            }
            cursor += 17;
            continue;
        }

        if (line[cursor] == '(') {
            int start;
            int length;
            start = ++cursor;
            while (line[cursor] != '\0' && line[cursor] != ')') {
                ++cursor;
            }
            if (line[cursor] != ')') {
                sprintf(lexer->error, "line %d has unterminated '('", line_no);
                return 0;
            }
            length = cursor - start;
            if (length >= CPL_MAX_TEXT) {
                sprintf(lexer->error, "line %d has oversized parenthesized text", line_no);
                return 0;
            }
            sym = symtab_intern_n(lexer->symtab, line + start, length);
            if (sym == 0 && length > 0) {
                sprintf(lexer->error, "symbol table exhausted near line %d", line_no);
                return 0;
            }
            if (!lexer_emit(lexer->out, TOK_PAREN_TEXT, sym, line_no, column, lexer->error, sizeof(lexer->error))) {
                return 0;
            }
            ++cursor;
            continue;
        }

        if (line[cursor] == ':') {
            if (!lexer_emit(lexer->out, TOK_COLON, 0, line_no, column, lexer->error, sizeof(lexer->error))) {
                return 0;
            }
            ++cursor;
            continue;
        }

        if (line[cursor] == '=') {
            char value[CPL_MAX_TEXT];
            int start;
            int end;
            int len;

            if (!lexer_emit(lexer->out, TOK_EQUALS, 0, line_no, column, lexer->error, sizeof(lexer->error))) {
                return 0;
            }

            ++cursor;
            while (line[cursor] == ' ' || line[cursor] == '\t') {
                ++cursor;
            }

            start = cursor;
            end = (int)strlen(line);
            while (end > start && (line[end - 1] == ' ' || line[end - 1] == '\t')) {
                --end;
            }
            len = end - start;
            if (len >= CPL_MAX_TEXT) {
                sprintf(lexer->error, "line %d has oversized value text", line_no);
                return 0;
            }
            if (len > 0) {
                memcpy(value, line + start, (size_t)len);
            }
            value[len] = '\0';
            lexer_trim_right(value);
            sym = symtab_intern(lexer->symtab, value);
            if (sym == 0 && value[0] != '\0') {
                sprintf(lexer->error, "symbol table exhausted near line %d", line_no);
                return 0;
            }
            if (!lexer_emit(lexer->out, TOK_VALUE_TEXT, sym, line_no, column + 1, lexer->error, sizeof(lexer->error))) {
                return 0;
            }
            cursor = end;
            continue;
        }

        if (lexer_is_ident_start((unsigned char)line[cursor])) {
            char ident[CPL_MAX_TEXT];
            int start;
            int len;
            TokenKind kind;

            start = cursor;
            ++cursor;
            while (lexer_is_ident_char((unsigned char)line[cursor])) {
                ++cursor;
            }
            len = cursor - start;
            if (len >= CPL_MAX_TEXT) {
                sprintf(lexer->error, "line %d has oversized identifier", line_no);
                return 0;
            }
            memcpy(ident, line + start, (size_t)len);
            ident[len] = '\0';

            kind = lexer_keyword_kind(ident);
            sym = symtab_intern(lexer->symtab, ident);
            if (sym == 0) {
                sprintf(lexer->error, "symbol table exhausted near line %d", line_no);
                return 0;
            }
            if (!lexer_emit(lexer->out, kind, sym, line_no, start + 1, lexer->error, sizeof(lexer->error))) {
                return 0;
            }
            continue;
        }

        sprintf(lexer->error, "unexpected character '%c' at line %d, column %d", line[cursor], line_no, column);
        return 0;
    }

    if (!lexer_emit(lexer->out, TOK_NEWLINE, 0, line_no, line_length + 1, lexer->error, sizeof(lexer->error))) {
        return 0;
    }

    for (i = 0; i < (int)strlen(line); ++i) {
        (void)i;
    }
    return 1;
}

int lexer_lex(Lexer *lexer, const char *source, Symtab *symtab, TokenStream *out)
{
    int indent_stack[CPL_MAX_INDENTS];
    int indent_count;
    const char *cursor;
    const char *line_start;
    int line_no;
    int line_length;

    lexer->source = source;
    lexer->symtab = symtab;
    lexer->out = out;
    lexer->error[0] = '\0';

    out->count = 0;
    indent_stack[0] = 0;
    indent_count = 1;
    cursor = source;
    line_start = source;
    line_no = 1;

    while (*cursor != '\0') {
        if (*cursor == '\n') {
            line_length = (int)(cursor - line_start);
            if (!lexer_process_line(lexer, line_start, line_length, line_no, indent_stack, &indent_count)) {
                return 0;
            }
            ++cursor;
            line_start = cursor;
            ++line_no;
        } else {
            ++cursor;
        }
    }

    if (cursor != line_start) {
        line_length = (int)(cursor - line_start);
        if (!lexer_process_line(lexer, line_start, line_length, line_no, indent_stack, &indent_count)) {
            return 0;
        }
    }

    while (indent_count > 1) {
        --indent_count;
        if (!lexer_emit(out, TOK_DEDENT, 0, line_no, 1, lexer->error, sizeof(lexer->error))) {
            return 0;
        }
    }

    if (!lexer_emit(out, TOK_EOF, 0, line_no, 1, lexer->error, sizeof(lexer->error))) {
        return 0;
    }

    return 1;
}

void lexer_dump(const TokenStream *tokens, const Symtab *symtab, FILE *out)
{
    int i;
    for (i = 0; i < tokens->count; ++i) {
        const Token *tok;
        tok = &tokens->items[i];
        fprintf(out, "%4d:%-3d %-18s", tok->line, tok->column, token_kind_name(tok->kind));
        if (tok->sym != 0) {
            fprintf(out, " %s", symtab_get(symtab, tok->sym));
        }
        fputc('\n', out);
    }
}
