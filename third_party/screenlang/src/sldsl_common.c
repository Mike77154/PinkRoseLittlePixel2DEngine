#include "sldsl_internal.h"

int sldsl_ch_space(int ch)
{
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '\f' || ch == '\v';
}

int sldsl_ch_name_start(int ch)
{
    return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_';
}

int sldsl_ch_name(int ch)
{
    return sldsl_ch_name_start(ch) || (ch >= '0' && ch <= '9');
}

int sldsl_len(const char *s)
{
    if (s == 0) return 0;
    return (int)strlen(s);
}

int sldsl_eq(const char *a, const char *b)
{
    if (a == 0 || b == 0) return 0;
    return strcmp(a, b) == 0;
}

int sldsl_n_eq(const char *a, const char *b, int n)
{
    if (a == 0 || b == 0 || n < 0) return 0;
    return strncmp(a, b, (unsigned int)n) == 0;
}

void sldsl_zero(void *ptr, int size)
{
    if (ptr == 0 || size <= 0) return;
    memset(ptr, 0, (unsigned int)size);
}

void sldsl_copy(char *dst, int dst_size, const char *src)
{
    int i;
    if (dst == 0 || dst_size <= 0) return;
    dst[0] = '\0';
    if (src == 0) return;
    for (i = 0; i < dst_size - 1 && src[i] != '\0'; ++i) dst[i] = src[i];
    dst[i] = '\0';
}

void sldsl_copy_len(char *dst, int dst_size, const char *src, int len)
{
    int i;
    if (dst == 0 || dst_size <= 0) return;
    dst[0] = '\0';
    if (src == 0 || len <= 0) return;
    if (len > dst_size - 1) len = dst_size - 1;
    for (i = 0; i < len; ++i) dst[i] = src[i];
    dst[i] = '\0';
}

void sldsl_join2(char *dst, int dst_size, const char *a, const char *b)
{
    int i;
    int j;
    if (dst == 0 || dst_size <= 0) return;
    dst[0] = '\0';
    i = 0;
    if (a != 0) {
        for (j = 0; a[j] != '\0' && i < dst_size - 1; ++j) {
            dst[i] = a[j];
            ++i;
        }
    }
    if (b != 0) {
        for (j = 0; b[j] != '\0' && i < dst_size - 1; ++j) {
            dst[i] = b[j];
            ++i;
        }
    }
    dst[i] = '\0';
}

void sldsl_trim_bounds(const char *s, int len, int *out_start, int *out_len)
{
    int a;
    int b;
    a = 0;
    while (a < len && sldsl_ch_space((unsigned char)s[a])) ++a;
    b = len;
    while (b > a && sldsl_ch_space((unsigned char)s[b - 1])) --b;
    if (out_start != 0) *out_start = a;
    if (out_len != 0) *out_len = b - a;
}

void sldsl_trim_copy(char *dst, int dst_size, const char *s, int len)
{
    int a;
    int n;
    sldsl_trim_bounds(s, len, &a, &n);
    sldsl_copy_len(dst, dst_size, s + a, n);
}

int sldsl_first_word_len(const char *s)
{
    int i;
    if (s == 0) return 0;
    for (i = 0; s[i] != '\0'; ++i) {
        if (sldsl_ch_space((unsigned char)s[i]) || s[i] == ':' || s[i] == '(' || s[i] == '=') return i;
    }
    return i;
}

int sldsl_find_matching_rparen(const char *s, int lp)
{
    int i;
    int depth;
    int quote;
    int esc;
    char c;
    if (s == 0 || lp < 0 || s[lp] != '(') return -1;
    depth = 0;
    quote = 0;
    esc = 0;
    for (i = lp; s[i] != '\0'; ++i) {
        c = s[i];
        if (quote) {
            if (esc) { esc = 0; continue; }
            if (c == '\\') { esc = 1; continue; }
            if (c == quote) quote = 0;
            continue;
        }
        if (c == '"' || c == '\'') { quote = c; continue; }
        if (c == '(') { ++depth; continue; }
        if (c == ')') {
            --depth;
            if (depth == 0) return i;
            continue;
        }
    }
    return -1;
}

int sldsl_find_char_top(const char *s, char target)
{
    int i;
    int depth;
    int quote;
    int esc;
    char c;
    if (s == 0) return -1;
    depth = 0;
    quote = 0;
    esc = 0;
    for (i = 0; s[i] != '\0'; ++i) {
        c = s[i];
        if (quote) {
            if (esc) { esc = 0; continue; }
            if (c == '\\') { esc = 1; continue; }
            if (c == quote) quote = 0;
            continue;
        }
        if (c == '"' || c == '\'') { quote = c; continue; }
        if (c == '(' || c == '[' || c == '{') { ++depth; continue; }
        if (c == ')' || c == ']' || c == '}') {
            if (depth > 0) --depth;
            continue;
        }
        if (depth == 0 && c == target) return i;
    }
    return -1;
}

int sldsl_strip_comment(char *line)
{
    int i;
    int quote;
    int esc;
    char c;
    if (line == 0) return 0;
    quote = 0;
    esc = 0;
    for (i = 0; line[i] != '\0'; ++i) {
        c = line[i];
        if (quote) {
            if (esc) { esc = 0; continue; }
            if (c == '\\') { esc = 1; continue; }
            if (c == quote) quote = 0;
            continue;
        }
        if (c == '"' || c == '\'') { quote = c; continue; }
        if (c == '#') { line[i] = '\0'; return i; }
    }
    return i;
}

int sldsl_indent_of(const char *line)
{
    int i;
    int col;
    if (line == 0) return 0;
    col = 0;
    for (i = 0; line[i] != '\0'; ++i) {
        if (line[i] == ' ') ++col;
        else if (line[i] == '\t') col += 4;
        else break;
    }
    return col;
}

int sldsl_has_suffix_colon(char *line)
{
    int len;
    if (line == 0) return 0;
    len = sldsl_len(line);
    while (len > 0 && sldsl_ch_space((unsigned char)line[len - 1])) --len;
    return (len > 0 && line[len - 1] == ':') ? 1 : 0;
}

void sldsl_remove_suffix_colon(char *line)
{
    int len;
    if (line == 0) return;
    len = sldsl_len(line);
    while (len > 0 && sldsl_ch_space((unsigned char)line[len - 1])) --len;
    if (len > 0 && line[len - 1] == ':') line[len - 1] = '\0';
}

int sldsl_split_top_ws(const char *s, char out[][SLDSL_TEXT_SIZE], int max)
{
    int i;
    int count;
    int start;
    int depth;
    int quote;
    int esc;
    char c;
    count = 0;
    i = 0;
    while (s != 0 && s[i] != '\0' && count < max) {
        while (s[i] != '\0' && sldsl_ch_space((unsigned char)s[i])) ++i;
        if (s[i] == '\0') break;
        start = i;
        depth = 0;
        quote = 0;
        esc = 0;
        for (; s[i] != '\0'; ++i) {
            c = s[i];
            if (quote) {
                if (esc) { esc = 0; continue; }
                if (c == '\\') { esc = 1; continue; }
                if (c == quote) quote = 0;
                continue;
            }
            if (c == '"' || c == '\'') { quote = c; continue; }
            if (c == '(' || c == '[' || c == '{') { ++depth; continue; }
            if (c == ')' || c == ']' || c == '}') {
                if (depth > 0) --depth;
                continue;
            }
            if (depth == 0 && sldsl_ch_space((unsigned char)c)) break;
        }
        sldsl_trim_copy(out[count], SLDSL_TEXT_SIZE, s + start, i - start);
        ++count;
    }
    return count;
}


int sldsl_is_action_property(const char *name)
{
    if (name == 0) return 0;
    if (sldsl_eq(name, "action")) return 1;
    if (sldsl_eq(name, "hovered")) return 1;
    if (sldsl_eq(name, "unhovered")) return 1;
    if (sldsl_eq(name, "alternate")) return 1;
    if (sldsl_eq(name, "clicked")) return 1;
    if (sldsl_eq(name, "released")) return 1;
    return 0;
}

void sldsl_make_pos_key(char *dst, int dst_size, int pos_idx)
{
    char tmp[16];
    int tens;
    int ones;
    if (dst == 0 || dst_size <= 0) return;
    if (pos_idx < 0) pos_idx = 0;
    if (pos_idx > 99) pos_idx = 99;
    tens = pos_idx / 10;
    ones = pos_idx - tens * 10;
    tmp[0] = 'p';
    tmp[1] = 'o';
    tmp[2] = 's';
    tmp[3] = '_';
    tmp[4] = (char)('0' + tens);
    tmp[5] = (char)('0' + ones);
    tmp[6] = '\0';
    sldsl_copy(dst, dst_size, tmp);
}

void sldsl_msg1(char *dst, int dst_size, const char *a)
{
    sldsl_copy(dst, dst_size, a);
}

void sldsl_msg2(char *dst, int dst_size, const char *a, const char *b)
{
    sldsl_join2(dst, dst_size, a, b);
}

void sldsl_msg3(char *dst, int dst_size, const char *a, const char *b, const char *c)
{
    char tmp[SLDSL_TEXT_SIZE];
    sldsl_join2(tmp, SLDSL_TEXT_SIZE, a, b);
    sldsl_join2(dst, dst_size, tmp, c);
}

void sldsl_emit(SlDslEmitFn emit, void *user, const char *s)
{
    if (emit != 0 && s != 0) emit(user, s);
}

void sldsl_emit_char(SlDslEmitFn emit, void *user, char ch)
{
    char buf[2];
    buf[0] = ch;
    buf[1] = '\0';
    sldsl_emit(emit, user, buf);
}

void sldsl_emit_int(SlDslEmitFn emit, void *user, int value)
{
    char buf[32];
    char rev[32];
    int neg;
    int i;
    int n;
    unsigned int v;
    neg = 0;
    if (value < 0) {
        neg = 1;
        v = (unsigned int)(0 - (value + 1));
        v += 1u;
    } else {
        v = (unsigned int)value;
    }
    i = 0;
    if (v == 0u) {
        rev[i] = '0';
        ++i;
    } else {
        while (v > 0u && i < 30) {
            rev[i] = (char)('0' + (int)(v % 10u));
            v = v / 10u;
            ++i;
        }
    }
    n = 0;
    if (neg) {
        buf[n] = '-';
        ++n;
    }
    while (i > 0 && n < 31) {
        --i;
        buf[n] = rev[i];
        ++n;
    }
    buf[n] = '\0';
    sldsl_emit(emit, user, buf);
}

void sldsl_emit_int_pad3(SlDslEmitFn emit, void *user, int value)
{
    if (value >= 0 && value < 10) sldsl_emit(emit, user, "00");
    else if (value >= 0 && value < 100) sldsl_emit(emit, user, "0");
    sldsl_emit_int(emit, user, value);
}

void sldsl_emit_indent(SlDslEmitFn emit, void *user, int depth)
{
    int i;
    for (i = 0; i < depth; ++i) sldsl_emit(emit, user, "  ");
}

void sldsl_emit_lf(SlDslEmitFn emit, void *user)
{
    sldsl_emit(emit, user, "\n");
}

int sldsl_spec_has_positional(const SlDslStmtSpec *spec, const char *name)
{
    int i;
    if (spec == 0 || name == 0) return 0;
    for (i = 0; i < spec->positional_count; ++i) {
        if (sldsl_eq(spec->positional[i], name)) return 1;
    }
    return 0;
}
