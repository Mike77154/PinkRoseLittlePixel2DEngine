#include "sldsl_internal.h"

static void parse_header_props(const SlDslRegistry *r, SlDslAst *ast, int node, int rule_kind, const char *tail, int line, int column)
{
    char buf[SLDSL_LINE_SIZE];
    char words[64][SLDSL_TEXT_SIZE];
    int count;
    int pos;
    int i;
    int start;
    int end;
    if (tail == 0 || tail[0] == '\0') return;
    sldsl_copy(buf, SLDSL_LINE_SIZE, tail);
    count = 0;
    pos = 0;
    while (buf[pos] != '\0' && count < 64) {
        while (buf[pos] != '\0' && sldsl_ch_space((unsigned char)buf[pos])) ++pos;
        if (buf[pos] == '\0') break;
        start = pos;
        while (buf[pos] != '\0' && !sldsl_ch_space((unsigned char)buf[pos])) ++pos;
        end = pos;
        sldsl_copy_len(words[count], SLDSL_TEXT_SIZE, buf + start, end - start);
        ++count;
    }
    i = 0;
    while (i < count) {
        if (sldsl_find_rule(r, rule_kind, words[i]) >= 0) {
            if (i + 1 < count && sldsl_find_rule(r, rule_kind, words[i + 1]) < 0) {
                sldsl_ast_add_clause(ast, node, words[i], words[i + 1], line, column);
                i += 2;
            } else {
                sldsl_ast_add_clause(ast, node, words[i], "1", line, column);
                ++i;
            }
        } else {
            sldsl_ast_add_clause(ast, node, "tail", words[i], line, column);
            ++i;
        }
    }
}

static int parent_property_spec(const SlDslRegistry *r, const SlDslAst *ast, int parent, const char *word, const SlDslStmtSpec **out_spec)
{
    const SlDslStmtSpec *spec;
    if (out_spec != 0) *out_spec = 0;
    if (r == 0 || ast == 0 || parent < 0 || parent >= ast->node_count || word == 0) return 0;
    if (ast->nodes[parent].kind != SLDSL_NODE_STMT) return 0;
    spec = sldsl_find_spec(r, ast->nodes[parent].head);
    if (spec == 0) return 0;
    if (sldsl_spec_has_property(spec, word) == 0) return 0;
    if (out_spec != 0) *out_spec = spec;
    return 1;
}

static void add_property_pair(SlDslAst *ast, int parent, int prop_node, const char *key, const char *value, int line, int col)
{
    if (parent >= 0) sldsl_ast_add_clause(ast, parent, key, value, line, col);
    if (prop_node >= 0) sldsl_ast_add_clause(ast, prop_node, key, value, line, col);
}

static void parse_property_list_for_parent(const SlDslStmtSpec *spec, SlDslAst *ast, int parent, int prop_node, const char *content, int line, int col)
{
    char segs[96][SLDSL_TEXT_SIZE];
    int count;
    int i;
    const char *value;
    const char *key;
    if (spec == 0 || content == 0) return;
    count = sldsl_split_top_ws(content, segs, 96);
    i = 0;
    while (i < count) {
        if (sldsl_spec_has_property(spec, segs[i])) {
            key = segs[i];
            value = "1";
            if (i + 1 < count && sldsl_spec_has_property(spec, segs[i + 1]) == 0) {
                value = segs[i + 1];
                i += 2;
            } else {
                ++i;
            }
            add_property_pair(ast, parent, prop_node, key, value, line, col);
        } else {
            if (prop_node >= 0) sldsl_ast_add_clause(ast, prop_node, "tail", segs[i], line, col);
            ++i;
        }
    }
}

static void parse_common_tail(const SlDslRegistry *r, SlDslAst *ast, int node, const char *head, const char *tail, int line, int col)
{
    const SlDslStmtSpec *spec;
    char segs[96][SLDSL_TEXT_SIZE];
    int count;
    int i;
    int pos_idx;
    int prop_mode;
    char key[SLDSL_NAME_SIZE];
    spec = sldsl_find_spec(r, head);
    if (spec == 0) return;
    ast->nodes[node].spec_index = (int)(spec - r->specs);
    count = sldsl_split_top_ws(tail, segs, 96);
    pos_idx = 0;
    prop_mode = 0;
    for (i = 0; i < count; ++i) {
        if (!prop_mode) {
            if (pos_idx < spec->positional_count) {
                sldsl_make_pos_key(key, SLDSL_NAME_SIZE, pos_idx);
                sldsl_ast_add_clause(ast, node, key, segs[i], line, col);
                sldsl_ast_add_clause(ast, node, spec->positional[pos_idx], segs[i], line, col);
                ++pos_idx;
                continue;
            }
            if (sldsl_spec_has_property(spec, segs[i])) prop_mode = 1;
            else {
                sldsl_make_pos_key(key, SLDSL_NAME_SIZE, pos_idx);
                sldsl_ast_add_clause(ast, node, key, segs[i], line, col);
                ++pos_idx;
                continue;
            }
        }
        if (prop_mode) {
            if (sldsl_spec_has_property(spec, segs[i])) {
                if (i + 1 < count && sldsl_spec_has_property(spec, segs[i + 1]) == 0) {
                    sldsl_ast_add_clause(ast, node, segs[i], segs[i + 1], line, col);
                    ++i;
                } else {
                    sldsl_ast_add_clause(ast, node, segs[i], "1", line, col);
                }
            } else {
                sldsl_ast_add_clause(ast, node, "tail", segs[i], line, col);
            }
        }
    }
}


static int control_prop_word(const char *word)
{
    if (sldsl_eq(word, "action")) return 1;
    if (sldsl_eq(word, "id")) return 1;
    if (sldsl_eq(word, "as")) return 1;
    return 0;
}

static void parse_control_tail(SlDslAst *ast, int node, int kind, const char *tail, int line, int col)
{
    char segs[32][SLDSL_TEXT_SIZE];
    int count;
    int i;
    if (ast == 0 || node < 0 || tail == 0 || tail[0] == '\0') return;
    count = sldsl_split_top_ws(tail, segs, 32);
    if (count <= 0) return;
    if (kind == SLDSL_NODE_ON) {
        sldsl_ast_add_clause(ast, node, "event", segs[0], line, col);
        i = 1;
        while (i < count) {
            if (control_prop_word(segs[i])) {
                if (i + 1 < count) {
                    sldsl_ast_add_clause(ast, node, segs[i], segs[i + 1], line, col);
                    i += 2;
                } else {
                    sldsl_ast_add_clause(ast, node, segs[i], "1", line, col);
                    ++i;
                }
            } else {
                sldsl_ast_add_clause(ast, node, "tail", segs[i], line, col);
                ++i;
            }
        }
        return;
    }
    if (kind == SLDSL_NODE_USE) {
        sldsl_ast_add_clause(ast, node, "target", segs[0], line, col);
        i = 1;
        while (i < count) {
            if (control_prop_word(segs[i])) {
                if (i + 1 < count) {
                    sldsl_ast_add_clause(ast, node, segs[i], segs[i + 1], line, col);
                    i += 2;
                } else {
                    sldsl_ast_add_clause(ast, node, segs[i], "1", line, col);
                    ++i;
                }
            } else {
                sldsl_ast_add_clause(ast, node, "tail", segs[i], line, col);
                ++i;
            }
        }
        return;
    }
}

static int control_kind_from_word(const char *word)
{
    if (sldsl_eq(word, "if")) return SLDSL_NODE_IF;
    if (sldsl_eq(word, "elif")) return SLDSL_NODE_ELIF;
    if (sldsl_eq(word, "else")) return SLDSL_NODE_ELSE;
    if (sldsl_eq(word, "showif")) return SLDSL_NODE_SHOWIF;
    if (sldsl_eq(word, "for")) return SLDSL_NODE_FOR;
    if (sldsl_eq(word, "on")) return SLDSL_NODE_ON;
    if (sldsl_eq(word, "use")) return SLDSL_NODE_USE;
    if (sldsl_eq(word, "transclude")) return SLDSL_NODE_TRANSCLUDE;
    if (sldsl_eq(word, "has")) return SLDSL_NODE_HAS;
    if (sldsl_eq(word, "python")) return SLDSL_NODE_PYTHON;
    if (sldsl_eq(word, "default")) return SLDSL_NODE_DEFAULT;
    return SLDSL_NODE_INVALID;
}

static void add_unknown_diag(const SlDslParseOptions *options, SlDslDiagList *diags, const char *word, int line_no, int indent)
{
    char msg[SLDSL_TEXT_SIZE];
    int level;
    if (diags == 0) return;
    sldsl_msg3(msg, SLDSL_TEXT_SIZE, "unknown screen statement '", word, "'");
    level = SLDSL_DIAG_WARNING;
    if (options != 0) {
        if (options->strict_unknown_statement || !options->allow_raw_lines) level = SLDSL_DIAG_ERROR;
    }
    sldsl_diag_add(diags, level, line_no, indent, msg);
}

static int line_to_node(const SlDslRegistry *r, SlDslAst *ast, int parent, char *content, int line_no, int indent, int has_block, const SlDslParseOptions *options, SlDslDiagList *diags)
{
    char word[SLDSL_NAME_SIZE];
    char tail[SLDSL_TEXT_SIZE];
    int wlen;
    int node;
    int kind;
    int eqpos;
    const SlDslStmtSpec *parent_spec;
    int ck;
    wlen = sldsl_first_word_len(content);
    sldsl_copy_len(word, SLDSL_NAME_SIZE, content, wlen);
    sldsl_trim_copy(tail, SLDSL_TEXT_SIZE, content + wlen, sldsl_len(content + wlen));

    if (content[0] == '$') {
        char py_tail[SLDSL_TEXT_SIZE];
        sldsl_trim_copy(py_tail, SLDSL_TEXT_SIZE, content + 1, sldsl_len(content + 1));
        return sldsl_ast_add_node(ast, SLDSL_NODE_PYTHON, parent, "$", py_tail, line_no, indent, has_block);
    }

    if (sldsl_eq(word, "screen")) {
        char head[SLDSL_TEXT_SIZE];
        char params[SLDSL_TEXT_SIZE];
        char rest[SLDSL_TEXT_SIZE];
        char *lp_ptr;
        int lp;
        int rp;
        int fw;
        head[0] = '\0';
        params[0] = '\0';
        rest[0] = '\0';
        sldsl_trim_copy(rest, SLDSL_TEXT_SIZE, tail, sldsl_len(tail));
        lp_ptr = strchr(rest, '(');
        lp = lp_ptr != 0 ? (int)(lp_ptr - rest) : -1;
        if (lp >= 0) {
            rp = sldsl_find_matching_rparen(rest, lp);
            sldsl_trim_copy(head, SLDSL_TEXT_SIZE, rest, lp);
            if (rp >= 0) {
                sldsl_copy_len(params, SLDSL_TEXT_SIZE, rest + lp + 1, rp - lp - 1);
                sldsl_trim_copy(rest, SLDSL_TEXT_SIZE, rest + rp + 1, sldsl_len(rest + rp + 1));
            }
        } else {
            fw = sldsl_first_word_len(rest);
            sldsl_copy_len(head, SLDSL_TEXT_SIZE, rest, fw);
            sldsl_trim_copy(rest, SLDSL_TEXT_SIZE, rest + fw, sldsl_len(rest + fw));
        }
        node = sldsl_ast_add_node(ast, SLDSL_NODE_SCREEN, parent, head, params, line_no, indent, has_block);
        if (params[0] != '\0') sldsl_ast_add_clause(ast, node, "params", params, line_no, indent);
        parse_header_props(r, ast, node, SLDSL_RULE_SCREEN_HEADER_PROP, rest, line_no, indent);
        return node;
    }

    if (sldsl_eq(word, "style")) {
        char name[SLDSL_TEXT_SIZE];
        char rest[SLDSL_TEXT_SIZE];
        int fw;
        fw = sldsl_first_word_len(tail);
        sldsl_copy_len(name, SLDSL_TEXT_SIZE, tail, fw);
        sldsl_trim_copy(rest, SLDSL_TEXT_SIZE, tail + fw, sldsl_len(tail + fw));
        node = sldsl_ast_add_node(ast, SLDSL_NODE_STYLE, parent, name, rest, line_no, indent, has_block);
        parse_header_props(r, ast, node, SLDSL_RULE_STYLE_HEADER_PROP, rest, line_no, indent);
        return node;
    }

    if (sldsl_eq(word, "translate")) return sldsl_ast_add_node(ast, SLDSL_NODE_TRANSLATE, parent, word, tail, line_no, indent, has_block);

    eqpos = sldsl_find_char_top(content, '=');

    if (parent >= 0 && parent < ast->node_count && ast->nodes[parent].kind == SLDSL_NODE_STYLE) {
        node = sldsl_ast_add_node(ast, SLDSL_NODE_PROP, parent, word, tail, line_no, indent, has_block);
        if (eqpos > 0) {
            char key[SLDSL_TEXT_SIZE];
            char val[SLDSL_TEXT_SIZE];
            sldsl_trim_copy(key, SLDSL_TEXT_SIZE, content, eqpos);
            sldsl_trim_copy(val, SLDSL_TEXT_SIZE, content + eqpos + 1, sldsl_len(content + eqpos + 1));
            sldsl_copy(ast->nodes[node].head, SLDSL_TEXT_SIZE, key);
            sldsl_copy(ast->nodes[node].tail, SLDSL_TEXT_SIZE, val);
            sldsl_ast_add_clause(ast, node, key, val, line_no, indent);
        } else {
            sldsl_ast_add_clause(ast, node, word, tail[0] != '\0' ? tail : "1", line_no, indent);
        }
        return node;
    }

    ck = control_kind_from_word(word);
    if (ck != SLDSL_NODE_INVALID) {
        node = sldsl_ast_add_node(ast, ck, parent, word, tail, line_no, indent, has_block);
        parse_control_tail(ast, node, ck, tail, line_no, indent);
        return node;
    }

    if (parent >= 0 && parent < ast->node_count && ast->nodes[parent].kind == SLDSL_NODE_STYLE) {
        char style_value[SLDSL_TEXT_SIZE];
        sldsl_trim_copy(style_value, SLDSL_TEXT_SIZE, tail, sldsl_len(tail));
        if (style_value[0] == '=') sldsl_trim_copy(style_value, SLDSL_TEXT_SIZE, style_value + 1, sldsl_len(style_value + 1));
        node = sldsl_ast_add_node(ast, SLDSL_NODE_PROP, parent, word, style_value, line_no, indent, has_block);
        sldsl_ast_add_clause(ast, parent, word, style_value, line_no, indent);
        sldsl_ast_add_clause(ast, node, word, style_value, line_no, indent);
        return node;
    }

    if (parent_property_spec(r, ast, parent, word, &parent_spec)) {
        node = sldsl_ast_add_node(ast, SLDSL_NODE_PROP, parent, word, tail, line_no, indent, has_block);
        parse_property_list_for_parent(parent_spec, ast, parent, node, content, line_no, indent);
        return node;
    }

    kind = SLDSL_NODE_STMT;
    if (eqpos > 0) kind = SLDSL_NODE_PROP;
    else if (sldsl_find_spec(r, word) == 0 && sldsl_find_rule(r, SLDSL_RULE_STMT, word) < 0) {
        add_unknown_diag(options, diags, word, line_no, indent);
        kind = SLDSL_NODE_RAW;
    }
    node = sldsl_ast_add_node(ast, kind, parent, word, tail, line_no, indent, has_block);
    if (kind == SLDSL_NODE_STMT) {
        parse_common_tail(r, ast, node, word, tail, line_no, indent);
    } else if (kind == SLDSL_NODE_PROP && eqpos > 0) {
        char key[SLDSL_TEXT_SIZE];
        char val[SLDSL_TEXT_SIZE];
        sldsl_trim_copy(key, SLDSL_TEXT_SIZE, content, eqpos);
        sldsl_trim_copy(val, SLDSL_TEXT_SIZE, content + eqpos + 1, sldsl_len(content + eqpos + 1));
        sldsl_copy(ast->nodes[node].head, SLDSL_TEXT_SIZE, key);
        sldsl_copy(ast->nodes[node].tail, SLDSL_TEXT_SIZE, val);
        sldsl_ast_add_clause(ast, node, key, val, line_no, indent);
    }
    return node;
}

static int next_source_line(const char **pp, char *line, int capacity, int *physical_len, int *too_long)
{
    const char *p;
    int len;
    int total;
    if (pp == 0 || *pp == 0 || line == 0 || capacity <= 0) return 0;
    p = *pp;
    if (*p == '\0') return 0;
    len = 0;
    total = 0;
    if (too_long != 0) *too_long = 0;
    while (p[0] != '\0' && p[0] != '\n') {
        if (len < capacity - 1) {
            line[len] = p[0];
            ++len;
        } else if (too_long != 0) {
            *too_long = 1;
        }
        ++p;
        ++total;
    }
    line[len] = '\0';
    if (p[0] == '\n') ++p;
    *pp = p;
    if (physical_len != 0) *physical_len = total;
    return 1;
}

static int max_line_from_options(const SlDslParseOptions *options)
{
    if (options != 0 && options->max_line_length > 0) return options->max_line_length;
    return SLDSL_LINE_SIZE - 1;
}

static void diag_line_too_long(SlDslDiagList *diags, int line_no, int length, int max_len)
{
    char msg[SLDSL_TEXT_SIZE];
    (void)length;
    (void)max_len;
    sldsl_copy(msg, SLDSL_TEXT_SIZE, "line too long");
    sldsl_diag_add(diags, SLDSL_DIAG_ERROR, line_no, 0, msg);
}

static int is_end_line(const char *content, int *out_count)
{
    int i;
    int n;
    int value;
    if (out_count != 0) *out_count = 0;
    if (content == 0) return 0;
    if (!sldsl_n_eq(content, "end", 3)) return 0;
    if (content[3] != '\0' && !sldsl_ch_space((unsigned char)content[3])) return 0;
    i = 3;
    while (content[i] != '\0' && sldsl_ch_space((unsigned char)content[i])) ++i;
    if (content[i] == '\0') {
        if (out_count != 0) *out_count = 1;
        return 1;
    }
    value = 0;
    n = 0;
    while (content[i] >= '0' && content[i] <= '9') {
        value = value * 10 + (content[i] - '0');
        ++i;
        ++n;
    }
    while (content[i] != '\0' && sldsl_ch_space((unsigned char)content[i])) ++i;
    if (n <= 0 || content[i] != '\0' || value <= 0) return -1;
    if (out_count != 0) *out_count = value;
    return 1;
}

static int content_is_continuation(const char *content)
{
    if (content == 0 || content[0] == '\0') return 0;
    if (sldsl_ch_name_start((unsigned char)content[0])) return 0;
    if (content[0] == '#') return 0;
    return 1;
}

static int append_tail_to_node(const SlDslRegistry *r, SlDslAst *ast, int node, const char *extra, int line_no, int indent, SlDslDiagList *diags)
{
    char combined[SLDSL_TEXT_SIZE];
    SlDslNode *n;
    if (ast == 0 || node <= 0 || node >= ast->node_count || extra == 0) return SLDSL_ERR;
    n = &ast->nodes[node];
    if (n->kind != SLDSL_NODE_STMT || n->has_block || n->tail[0] != '\0' || n->first_clause >= 0) {
        sldsl_diag_add(diags, SLDSL_DIAG_ERROR, line_no, indent, "orphan declarative continuation line");
        return SLDSL_ERR_PARSE;
    }
    combined[0] = '\0';
    sldsl_copy(combined, SLDSL_TEXT_SIZE, extra);
    sldsl_copy(n->tail, SLDSL_TEXT_SIZE, combined);
    parse_common_tail(r, ast, node, n->head, n->tail, n->line, n->column);
    return SLDSL_OK;
}

static int parse_source_indented(const SlDslRegistry *registry, const char *source, const char *source_name, const SlDslParseOptions *options, SlDslAst *ast, SlDslDiagList *diags)
{
    int indent_stack[128];
    int node_stack[128];
    int stack_top;
    const char *p;
    int line_no;
    int max_line;
    (void)source_name;
    if (registry == 0 || source == 0 || ast == 0) return SLDSL_ERR;
    sldsl_ast_init(ast);
    indent_stack[0] = -1;
    node_stack[0] = 0;
    stack_top = 0;
    p = source;
    line_no = 1;
    max_line = max_line_from_options(options);
    while (*p != '\0') {
        char line[SLDSL_LINE_SIZE];
        char content[SLDSL_LINE_SIZE];
        int physical_len;
        int too_long;
        int indent;
        int start;
        int clen;
        int has_block;
        int parent;
        int node;
        next_source_line(&p, line, SLDSL_LINE_SIZE, &physical_len, &too_long);
        if (too_long || physical_len > max_line) {
            diag_line_too_long(diags, line_no, physical_len, max_line);
            ++line_no;
            continue;
        }
        sldsl_strip_comment(line);
        indent = sldsl_indent_of(line);
        sldsl_trim_bounds(line, sldsl_len(line), &start, &clen);
        if (clen <= 0) {
            ++line_no;
            continue;
        }
        sldsl_copy_len(content, SLDSL_LINE_SIZE, line + start, clen);
        has_block = sldsl_has_suffix_colon(content);
        if (has_block) sldsl_remove_suffix_colon(content);
        while (stack_top > 0 && indent <= indent_stack[stack_top]) --stack_top;
        parent = node_stack[stack_top];
        node = line_to_node(registry, ast, parent, content, line_no, indent, has_block, options, diags);
        if (node < 0) return SLDSL_ERR_CAPACITY;
        if (has_block) {
            if (stack_top + 1 >= 128) return SLDSL_ERR_CAPACITY;
            ++stack_top;
            indent_stack[stack_top] = indent;
            node_stack[stack_top] = node;
        }
        ++line_no;
    }
    sldsl_validate_ast(registry, ast, options, diags);
    return diags != 0 && diags->error_count ? SLDSL_ERR_PARSE : SLDSL_OK;
}

static int parse_source_declarative(const SlDslRegistry *registry, const char *source, const char *source_name, const SlDslParseOptions *options, SlDslAst *ast, SlDslDiagList *diags)
{
    int node_stack[128];
    int stack_top;
    const char *p;
    int line_no;
    int last_node;
    int max_line;
    (void)source_name;
    if (registry == 0 || source == 0 || ast == 0) return SLDSL_ERR;
    sldsl_ast_init(ast);
    node_stack[0] = 0;
    stack_top = 0;
    p = source;
    line_no = 1;
    last_node = -1;
    max_line = max_line_from_options(options);
    while (*p != '\0') {
        char line[SLDSL_LINE_SIZE];
        char content[SLDSL_LINE_SIZE];
        int physical_len;
        int too_long;
        int indent;
        int start;
        int clen;
        int has_block;
        int parent;
        int node;
        int end_count;
        int end_rc;
        next_source_line(&p, line, SLDSL_LINE_SIZE, &physical_len, &too_long);
        if (too_long || physical_len > max_line) {
            diag_line_too_long(diags, line_no, physical_len, max_line);
            ++line_no;
            continue;
        }
        sldsl_strip_comment(line);
        indent = sldsl_indent_of(line);
        sldsl_trim_bounds(line, sldsl_len(line), &start, &clen);
        if (clen <= 0) {
            ++line_no;
            continue;
        }
        sldsl_copy_len(content, SLDSL_LINE_SIZE, line + start, clen);
        end_count = 0;
        end_rc = is_end_line(content, &end_count);
        if (end_rc != 0) {
            if (end_rc < 0) {
                sldsl_diag_add(diags, SLDSL_DIAG_ERROR, line_no, indent, "invalid end statement; use end or end N");
            } else if (end_count > stack_top) {
                sldsl_diag_add(diags, SLDSL_DIAG_ERROR, line_no, indent, "end closes more blocks than are open");
                stack_top = 0;
            } else {
                stack_top -= end_count;
            }
            last_node = -1;
            ++line_no;
            continue;
        }
        if (content_is_continuation(content)) {
            if (append_tail_to_node(registry, ast, last_node, content, line_no, indent, diags) != SLDSL_OK) {
                last_node = -1;
            }
            ++line_no;
            continue;
        }
        has_block = sldsl_has_suffix_colon(content);
        if (has_block) sldsl_remove_suffix_colon(content);
        parent = node_stack[stack_top];
        node = line_to_node(registry, ast, parent, content, line_no, indent, has_block, options, diags);
        if (node < 0) return SLDSL_ERR_CAPACITY;
        last_node = node;
        if (has_block) {
            if (stack_top + 1 >= 128) return SLDSL_ERR_CAPACITY;
            ++stack_top;
            node_stack[stack_top] = node;
        }
        ++line_no;
    }
    if (stack_top > 0) {
        sldsl_diag_add(diags, SLDSL_DIAG_ERROR, line_no, 0, "expected end before EOF; declarative block left open");
    }
    sldsl_validate_ast(registry, ast, options, diags);
    return diags != 0 && diags->error_count ? SLDSL_ERR_PARSE : SLDSL_OK;
}

static int detect_source_mode(const char *source)
{
    const char *p;
    int line_no;
    (void)line_no;
    if (source == 0) return SLDSL_PARSE_INDENTED;
    p = source;
    line_no = 1;
    while (*p != '\0') {
        char line[SLDSL_LINE_SIZE];
        char content[SLDSL_LINE_SIZE];
        int physical_len;
        int too_long;
        int start;
        int clen;
        int cnt;
        next_source_line(&p, line, SLDSL_LINE_SIZE, &physical_len, &too_long);
        if (!too_long) {
            sldsl_strip_comment(line);
            sldsl_trim_bounds(line, sldsl_len(line), &start, &clen);
            if (clen > 0) {
                sldsl_copy_len(content, SLDSL_LINE_SIZE, line + start, clen);
                if (is_end_line(content, &cnt) > 0) return SLDSL_PARSE_DECLARATIVE;
            }
        }
        ++line_no;
    }
    return SLDSL_PARSE_INDENTED;
}

int sldsl_parse_source_ex(const SlDslRegistry *registry, const char *source, const char *source_name, int parse_mode, const SlDslParseOptions *options, SlDslAst *ast, SlDslDiagList *diags)
{
    int mode;
    mode = parse_mode;
    if (mode == SLDSL_PARSE_AUTO || mode == SLDSL_PARSE_HYBRID) mode = detect_source_mode(source);
    if (mode == SLDSL_PARSE_DECLARATIVE) return parse_source_declarative(registry, source, source_name, options, ast, diags);
    return parse_source_indented(registry, source, source_name, options, ast, diags);
}

int sldsl_parse_source(const SlDslRegistry *registry, const char *source, const char *source_name, const SlDslParseOptions *options, SlDslAst *ast, SlDslDiagList *diags)
{
    int mode;
    mode = SLDSL_PARSE_INDENTED;
    if (options != 0) mode = options->parse_mode;
    return sldsl_parse_source_ex(registry, source, source_name, mode, options, ast, diags);
}
