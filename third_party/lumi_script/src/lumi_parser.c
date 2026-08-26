#include "lumi_parser.h"

static void log_msg(lumi_parser* p, int lvl, const char* msg)
{
    if (p != 0 && p->log != 0) {
        p->log(p->log_user, lvl, msg, lumi_cstr_len32(msg));
    }
}

void lumi_parser_init(lumi_parser* p,
                      const lumi_token* toks,
                      lumi_u16 tok_count,
                      lumi_ast* ast,
                      lumi_log_fn log,
                      void* log_user)
{
    p->toks = toks;
    p->tok_count = tok_count;
    p->pos = 0u;
    p->ast = ast;
    p->log = log;
    p->log_user = log_user;
    p->mode = (lumi_u8)LUMI_PARSE_FORGIVING;
    p->warnings = 0u;
    p->errors = 0u;
}

void lumi_parser_set_mode(lumi_parser* p, lumi_u8 mode)
{
    if (p != 0) p->mode = mode;
}

static const lumi_token* cur(const lumi_parser* p)
{
    if (p->tok_count == 0u) return 0;
    if (p->pos >= p->tok_count) return &p->toks[p->tok_count - 1u];
    return &p->toks[p->pos];
}

static const lumi_token* prev(const lumi_parser* p)
{
    if (p->pos == 0u) return &p->toks[0];
    return &p->toks[p->pos - 1u];
}

static lumi_bool at_kind(const lumi_parser* p, lumi_token_kind k)
{
    const lumi_token* t;
    t = cur(p);
    if (t == 0) return LUMI_FALSE;
    return (t->kind == k) ? LUMI_TRUE : LUMI_FALSE;
}

static lumi_bool match(lumi_parser* p, lumi_token_kind k)
{
    if (at_kind(p, k)) {
        p->pos = (lumi_u16)(p->pos + 1u);
        return LUMI_TRUE;
    }
    return LUMI_FALSE;
}

static void skip_newlines(lumi_parser* p)
{
    while (match(p, LUMI_TOK_NEWLINE)) {
    }
}

static lumi_bool is_body_close(const lumi_parser* p)
{
    if (at_kind(p, LUMI_TOK_KW_END)) return LUMI_TRUE;
    if (at_kind(p, LUMI_TOK_RBRACE)) return LUMI_TRUE;
    return LUMI_FALSE;
}

static lumi_bool is_arg_stop(const lumi_parser* p)
{
    if (at_kind(p, LUMI_TOK_NEWLINE)) return LUMI_TRUE;
    if (at_kind(p, LUMI_TOK_EOF)) return LUMI_TRUE;
    if (at_kind(p, LUMI_TOK_ARROW)) return LUMI_TRUE;
    if (at_kind(p, LUMI_TOK_FATARROW)) return LUMI_TRUE;
    if (at_kind(p, LUMI_TOK_RBRACE)) return LUMI_TRUE;
    return LUMI_FALSE;
}

static lumi_slice slice_between(const lumi_token* a, const lumi_token* b_inclusive)
{
    const char* start;
    const char* end;
    lumi_u32 len;
    if (a == 0 || b_inclusive == 0) return lumi_slice_from_parts(0, 0u);
    start = a->start;
    end = b_inclusive->start + b_inclusive->len;
    if (end < start) return lumi_slice_from_parts(start, 0u);
    len = (lumi_u32)(end - start);
    if (len > 0xFFFFu) len = 0xFFFFu;
    return lumi_slice_from_parts(start, (lumi_u16)len);
}

static void consume_to_line_end(lumi_parser* p)
{
    while (!at_kind(p, LUMI_TOK_EOF) && !at_kind(p, LUMI_TOK_NEWLINE)) {
        if (is_body_close(p)) break;
        p->pos = (lumi_u16)(p->pos + 1u);
    }
    match(p, LUMI_TOK_NEWLINE);
}

static lumi_u32 unit_to_ms(lumi_slice unit)
{
    if (lumi_slice_eq_cstr(unit, "ms")) return 1u;
    if (lumi_slice_eq_cstr(unit, "msec")) return 1u;
    if (lumi_slice_eq_cstr(unit, "millisecond")) return 1u;
    if (lumi_slice_eq_cstr(unit, "milliseconds")) return 1u;
    if (lumi_slice_eq_cstr(unit, "s")) return 1000u;
    if (lumi_slice_eq_cstr(unit, "sec")) return 1000u;
    if (lumi_slice_eq_cstr(unit, "second")) return 1000u;
    if (lumi_slice_eq_cstr(unit, "seconds")) return 1000u;
    if (lumi_slice_eq_cstr(unit, "min")) return 60000u;
    if (lumi_slice_eq_cstr(unit, "minute")) return 60000u;
    if (lumi_slice_eq_cstr(unit, "minutes")) return 60000u;
    return 0u;
}

static int add_arg_token(lumi_parser* p, lumi_list_builder* args, const lumi_token* t)
{
    lumi_id arg_id;
    int rc;
    rc = lumi_ast_new_arg(p->ast, lumi_token_as_slice(t), &arg_id);
    if (rc != LUMI_OK) return rc;
    return lumi_list_builder_push(p->ast, args, arg_id);
}

static int parse_arg_list_until_stop(lumi_parser* p, lumi_list_builder* args)
{
    int rc;
    lumi_list_builder_init(args);
    while (!is_arg_stop(p)) {
        if (at_kind(p, LUMI_TOK_COMMA) || at_kind(p, LUMI_TOK_LPAREN) || at_kind(p, LUMI_TOK_RPAREN)) {
            p->pos = (lumi_u16)(p->pos + 1u);
            continue;
        }
        rc = add_arg_token(p, args, cur(p));
        if (rc != LUMI_OK) return rc;
        p->pos = (lumi_u16)(p->pos + 1u);
    }
    return LUMI_OK;
}

static int parse_stmt(lumi_parser* p, lumi_id* out_stmt);

static int parse_body(lumi_parser* p, lumi_list_builder* out_body)
{
    int rc;
    lumi_id stmt;
    lumi_u8 opener;
    opener = 0u;
    lumi_list_builder_init(out_body);
    skip_newlines(p);
    if (match(p, LUMI_TOK_KW_BEGIN)) opener = 1u;
    else if (match(p, LUMI_TOK_KW_DO)) opener = 1u;
    else if (match(p, LUMI_TOK_LBRACE)) opener = 2u;
    skip_newlines(p);
    if (opener != 0u) {
        while (!at_kind(p, LUMI_TOK_EOF) && !is_body_close(p) && !at_kind(p, LUMI_TOK_KW_ELSE)) {
            rc = parse_stmt(p, &stmt);
            if (rc != LUMI_OK) return rc;
            if (stmt != LUMI_ID_NONE) {
                rc = lumi_list_builder_push(p->ast, out_body, stmt);
                if (rc != LUMI_OK) return rc;
            }
            skip_newlines(p);
        }
        if (opener == 2u) {
            if (!match(p, LUMI_TOK_RBRACE)) {
                p->errors = (lumi_u16)(p->errors + 1u);
                log_msg(p, LUMI_LOG_WARN, "parser: missing closing brace");
                if (p->mode == (lumi_u8)LUMI_PARSE_STRICT) return LUMI_ERR_PARSE;
            }
        } else {
            if (!match(p, LUMI_TOK_KW_END)) {
                p->errors = (lumi_u16)(p->errors + 1u);
                log_msg(p, LUMI_LOG_WARN, "parser: missing end");
                if (p->mode == (lumi_u8)LUMI_PARSE_STRICT) return LUMI_ERR_PARSE;
            }
        }
        match(p, LUMI_TOK_NEWLINE);
        return LUMI_OK;
    }
    rc = parse_stmt(p, &stmt);
    if (rc != LUMI_OK) return rc;
    if (stmt != LUMI_ID_NONE) {
        rc = lumi_list_builder_push(p->ast, out_body, stmt);
        if (rc != LUMI_OK) return rc;
    }
    return LUMI_OK;
}

static int parse_app_header(lumi_parser* p)
{
    if (!match(p, LUMI_TOK_KW_APP)) return LUMI_ERR_PARSE;
    if (lumi_token_is_word(cur(p)->kind)) {
        p->ast->app_name = lumi_token_as_slice(cur(p));
        p->pos = (lumi_u16)(p->pos + 1u);
    } else {
        p->warnings = (lumi_u16)(p->warnings + 1u);
        log_msg(p, LUMI_LOG_WARN, "parser: app missing name");
    }
    consume_to_line_end(p);
    return LUMI_OK;
}

static lumi_u8 block_kind_from_kw(lumi_token_kind k)
{
    if (k == LUMI_TOK_KW_SCENE) return (lumi_u8)LUMI_BLOCK_SCENE;
    if (k == LUMI_TOK_KW_SCREEN) return (lumi_u8)LUMI_BLOCK_SCREEN;
    if (k == LUMI_TOK_KW_TASK) return (lumi_u8)LUMI_BLOCK_TASK;
    if (k == LUMI_TOK_KW_FLOW) return (lumi_u8)LUMI_BLOCK_FLOW;
    if (k == LUMI_TOK_KW_FUNCTION) return (lumi_u8)LUMI_BLOCK_FUNCTION;
    return 0u;
}

static int parse_block(lumi_parser* p, lumi_id* out_node)
{
    lumi_token_kind kw;
    lumi_u8 bkind;
    lumi_slice name;
    lumi_list_builder body;
    lumi_node* n;
    lumi_id id;
    int rc;
    kw = cur(p)->kind;
    bkind = block_kind_from_kw(kw);
    p->pos = (lumi_u16)(p->pos + 1u);
    name = lumi_slice_from_parts(0, 0u);
    if (lumi_token_is_word(cur(p)->kind) || at_kind(p, LUMI_TOK_STRING)) {
        name = lumi_token_as_slice(cur(p));
        p->pos = (lumi_u16)(p->pos + 1u);
    }
    match(p, LUMI_TOK_COLON);
    skip_newlines(p);
    rc = parse_body(p, &body);
    if (rc != LUMI_OK) return rc;
    id = lumi_ast_new_node(p->ast, (lumi_u8)LUMI_NODE_BLOCK, &n);
    if (id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    n->as.block.block_kind = bkind;
    n->as.block.name = name;
    n->as.block.body = lumi_list_builder_head(&body);
    *out_node = id;
    return LUMI_OK;
}

static int parse_event(lumi_parser* p, lumi_id* out_node)
{
    const lumi_token* first;
    const lumi_token* last;
    lumi_slice spec;
    lumi_list_builder body;
    lumi_node* n;
    lumi_id id;
    int rc;
    p->pos = (lumi_u16)(p->pos + 1u);
    first = cur(p);
    last = prev(p);
    while (!at_kind(p, LUMI_TOK_EOF) && !at_kind(p, LUMI_TOK_NEWLINE) &&
           !at_kind(p, LUMI_TOK_KW_BEGIN) && !at_kind(p, LUMI_TOK_KW_DO) &&
           !at_kind(p, LUMI_TOK_LBRACE)) {
        last = cur(p);
        p->pos = (lumi_u16)(p->pos + 1u);
    }
    if (first == cur(p)) spec = lumi_slice_from_parts(0, 0u);
    else spec = slice_between(first, last);
    skip_newlines(p);
    rc = parse_body(p, &body);
    if (rc != LUMI_OK) return rc;
    id = lumi_ast_new_node(p->ast, (lumi_u8)LUMI_NODE_EVENT, &n);
    if (id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    n->as.event.spec = spec;
    n->as.event.body = lumi_list_builder_head(&body);
    *out_node = id;
    return LUMI_OK;
}

static int parse_rest_slice_stmt(lumi_parser* p, lumi_u8 kind, lumi_id* out_stmt)
{
    const lumi_token* first;
    const lumi_token* last;
    lumi_slice text;
    lumi_node* n;
    lumi_id id;
    p->pos = (lumi_u16)(p->pos + 1u);
    first = cur(p);
    last = prev(p);
    while (!at_kind(p, LUMI_TOK_EOF) && !at_kind(p, LUMI_TOK_NEWLINE) && !is_body_close(p)) {
        last = cur(p);
        p->pos = (lumi_u16)(p->pos + 1u);
    }
    if (first == cur(p)) text = lumi_slice_from_parts(0, 0u);
    else text = slice_between(first, last);
    match(p, LUMI_TOK_NEWLINE);
    id = lumi_ast_new_node(p->ast, kind, &n);
    if (id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    if (kind == (lumi_u8)LUMI_NODE_STMT_NOTE) n->as.note_.text = text;
    else n->as.return_.value = text;
    *out_stmt = id;
    return LUMI_OK;
}

static int parse_go_stmt(lumi_parser* p, lumi_id* out_stmt)
{
    lumi_node* n;
    lumi_id id;
    lumi_slice target;
    match(p, LUMI_TOK_KW_GO);
    target = lumi_slice_from_parts(0, 0u);
    if (lumi_token_is_word(cur(p)->kind) || at_kind(p, LUMI_TOK_STRING)) {
        target = lumi_token_as_slice(cur(p));
        p->pos = (lumi_u16)(p->pos + 1u);
    }
    consume_to_line_end(p);
    id = lumi_ast_new_node(p->ast, (lumi_u8)LUMI_NODE_STMT_GO, &n);
    if (id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    n->as.go_.target = target;
    *out_stmt = id;
    return LUMI_OK;
}

static int parse_wait_stmt(lumi_parser* p, lumi_id* out_stmt)
{
    lumi_node* n;
    lumi_id id;
    lumi_u32 value;
    lumi_u32 mult;
    lumi_u32 ms;
    lumi_slice unit;
    int ok;
    match(p, LUMI_TOK_KW_WAIT);
    value = 0u;
    unit = lumi_slice_from_parts(0, 0u);
    if (at_kind(p, LUMI_TOK_INT)) {
        value = lumi_parse_u32_slice(lumi_token_as_slice(cur(p)), &ok);
        if (!ok) value = 0u;
        p->pos = (lumi_u16)(p->pos + 1u);
    }
    if (lumi_token_is_word(cur(p)->kind)) {
        unit = lumi_token_as_slice(cur(p));
        p->pos = (lumi_u16)(p->pos + 1u);
    }
    mult = unit_to_ms(unit);
    if (mult == 0u) mult = 1u;
    if (value > 0xFFFFFFFFUL / mult) ms = 0xFFFFFFFFUL;
    else ms = value * mult;
    consume_to_line_end(p);
    id = lumi_ast_new_node(p->ast, (lumi_u8)LUMI_NODE_STMT_WAIT, &n);
    if (id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    n->as.wait_.ms = ms;
    *out_stmt = id;
    return LUMI_OK;
}

static int parse_restart_stmt(lumi_parser* p, lumi_id* out_stmt)
{
    lumi_node* n;
    lumi_id id;
    match(p, LUMI_TOK_KW_RESTART);
    consume_to_line_end(p);
    id = lumi_ast_new_node(p->ast, (lumi_u8)LUMI_NODE_STMT_RESTART, &n);
    if (id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    *out_stmt = id;
    return LUMI_OK;
}

static int parse_set_stmt(lumi_parser* p, lumi_id* out_stmt)
{
    lumi_u8 mode;
    lumi_slice name;
    lumi_slice value;
    const lumi_token* first;
    const lumi_token* last;
    lumi_node* n;
    lumi_id id;
    if (match(p, LUMI_TOK_KW_LET)) mode = (lumi_u8)LUMI_SET_DECLARE;
    else {
        match(p, LUMI_TOK_KW_SET);
        mode = (lumi_u8)LUMI_SET_ASSIGN;
    }
    name = lumi_slice_from_parts(0, 0u);
    value = lumi_slice_from_parts(0, 0u);
    if (lumi_token_is_word(cur(p)->kind)) {
        name = lumi_token_as_slice(cur(p));
        p->pos = (lumi_u16)(p->pos + 1u);
    }
    match(p, LUMI_TOK_EQ);
    first = cur(p);
    last = prev(p);
    while (!at_kind(p, LUMI_TOK_EOF) && !at_kind(p, LUMI_TOK_NEWLINE) && !is_body_close(p)) {
        last = cur(p);
        p->pos = (lumi_u16)(p->pos + 1u);
    }
    if (first != cur(p)) value = slice_between(first, last);
    match(p, LUMI_TOK_NEWLINE);
    id = lumi_ast_new_node(p->ast, (lumi_u8)LUMI_NODE_STMT_SET, &n);
    if (id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    n->as.set_.mode = mode;
    n->as.set_.name = name;
    n->as.set_.value = value;
    *out_stmt = id;
    return LUMI_OK;
}

static int parse_call_stmt(lumi_parser* p, lumi_id* out_stmt)
{
    lumi_slice target;
    lumi_list_builder args;
    lumi_node* n;
    lumi_id id;
    int rc;
    match(p, LUMI_TOK_KW_CALL);
    target = lumi_slice_from_parts(0, 0u);
    if (lumi_token_is_word(cur(p)->kind) || at_kind(p, LUMI_TOK_STRING)) {
        target = lumi_token_as_slice(cur(p));
        p->pos = (lumi_u16)(p->pos + 1u);
    }
    rc = parse_arg_list_until_stop(p, &args);
    if (rc != LUMI_OK) return rc;
    match(p, LUMI_TOK_NEWLINE);
    id = lumi_ast_new_node(p->ast, (lumi_u8)LUMI_NODE_STMT_CALL, &n);
    if (id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    n->as.call_.target = target;
    n->as.call_.args = lumi_list_builder_head(&args);
    *out_stmt = id;
    return LUMI_OK;
}

static int parse_emit_stmt(lumi_parser* p, lumi_id* out_stmt)
{
    lumi_slice event_name;
    lumi_list_builder args;
    lumi_node* n;
    lumi_id id;
    int rc;
    match(p, LUMI_TOK_KW_EMIT);
    event_name = lumi_slice_from_parts(0, 0u);
    if (lumi_token_is_word(cur(p)->kind) || at_kind(p, LUMI_TOK_STRING)) {
        event_name = lumi_token_as_slice(cur(p));
        p->pos = (lumi_u16)(p->pos + 1u);
    }
    rc = parse_arg_list_until_stop(p, &args);
    if (rc != LUMI_OK) return rc;
    match(p, LUMI_TOK_NEWLINE);
    id = lumi_ast_new_node(p->ast, (lumi_u8)LUMI_NODE_STMT_EMIT, &n);
    if (id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    n->as.emit_.event_name = event_name;
    n->as.emit_.args = lumi_list_builder_head(&args);
    *out_stmt = id;
    return LUMI_OK;
}

static int parse_cmd_stmt(lumi_parser* p, lumi_id* out_stmt)
{
    lumi_slice verb;
    lumi_list_builder args;
    lumi_id action;
    lumi_node* n;
    lumi_id id;
    int rc;
    verb = lumi_token_as_slice(cur(p));
    p->pos = (lumi_u16)(p->pos + 1u);
    rc = parse_arg_list_until_stop(p, &args);
    if (rc != LUMI_OK) return rc;
    action = LUMI_ID_NONE;
    if (match(p, LUMI_TOK_ARROW) || match(p, LUMI_TOK_FATARROW)) {
        skip_newlines(p);
        rc = parse_stmt(p, &action);
        if (rc != LUMI_OK) return rc;
    } else {
        match(p, LUMI_TOK_NEWLINE);
    }
    id = lumi_ast_new_node(p->ast, (lumi_u8)LUMI_NODE_STMT_CMD, &n);
    if (id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    n->as.cmd.verb = verb;
    n->as.cmd.args = lumi_list_builder_head(&args);
    n->as.cmd.action = action;
    *out_stmt = id;
    return LUMI_OK;
}

static lumi_slice parse_condition_until_body(lumi_parser* p)
{
    const lumi_token* first;
    const lumi_token* last;
    lumi_slice cond;
    first = cur(p);
    last = prev(p);
    while (!at_kind(p, LUMI_TOK_EOF) && !at_kind(p, LUMI_TOK_NEWLINE) &&
           !at_kind(p, LUMI_TOK_KW_THEN) && !at_kind(p, LUMI_TOK_KW_BEGIN) &&
           !at_kind(p, LUMI_TOK_KW_DO) && !at_kind(p, LUMI_TOK_LBRACE)) {
        last = cur(p);
        p->pos = (lumi_u16)(p->pos + 1u);
    }
    if (first == cur(p)) cond = lumi_slice_from_parts(0, 0u);
    else cond = slice_between(first, last);
    return cond;
}

static int parse_if_stmt(lumi_parser* p, lumi_id* out_stmt)
{
    lumi_slice cond;
    lumi_list_builder then_body;
    lumi_list_builder else_body;
    lumi_id else_head;
    lumi_node* n;
    lumi_id id;
    int rc;
    match(p, LUMI_TOK_KW_IF);
    cond = parse_condition_until_body(p);
    match(p, LUMI_TOK_KW_THEN);
    skip_newlines(p);
    rc = parse_body(p, &then_body);
    if (rc != LUMI_OK) return rc;
    else_head = LUMI_ID_NONE;
    skip_newlines(p);
    if (match(p, LUMI_TOK_KW_ELSE)) {
        skip_newlines(p);
        rc = parse_body(p, &else_body);
        if (rc != LUMI_OK) return rc;
        else_head = lumi_list_builder_head(&else_body);
    }
    id = lumi_ast_new_node(p->ast, (lumi_u8)LUMI_NODE_STMT_IF, &n);
    if (id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    n->as.if_.cond = cond;
    n->as.if_.then_body = lumi_list_builder_head(&then_body);
    n->as.if_.else_body = else_head;
    *out_stmt = id;
    return LUMI_OK;
}

static int parse_while_stmt(lumi_parser* p, lumi_id* out_stmt)
{
    lumi_slice cond;
    lumi_list_builder body;
    lumi_node* n;
    lumi_id id;
    int rc;
    match(p, LUMI_TOK_KW_WHILE);
    cond = parse_condition_until_body(p);
    skip_newlines(p);
    rc = parse_body(p, &body);
    if (rc != LUMI_OK) return rc;
    id = lumi_ast_new_node(p->ast, (lumi_u8)LUMI_NODE_STMT_WHILE, &n);
    if (id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    n->as.while_.cond = cond;
    n->as.while_.body = lumi_list_builder_head(&body);
    *out_stmt = id;
    return LUMI_OK;
}

static int parse_repeat_stmt(lumi_parser* p, lumi_id* out_stmt)
{
    lumi_u8 mode;
    lumi_u32 count;
    lumi_u32 every_ms;
    lumi_list_builder body;
    lumi_node* n;
    lumi_id id;
    int ok;
    int rc;
    match(p, LUMI_TOK_KW_REPEAT);
    mode = (lumi_u8)LUMI_REPEAT_TIMES;
    count = 1u;
    every_ms = 0u;
    if (at_kind(p, LUMI_TOK_KW_FOREVER)) {
        mode = (lumi_u8)LUMI_REPEAT_FOREVER;
        count = LUMI_MAX_VM_STEPS;
        p->pos = (lumi_u16)(p->pos + 1u);
    } else if (at_kind(p, LUMI_TOK_INT)) {
        count = lumi_parse_u32_slice(lumi_token_as_slice(cur(p)), &ok);
        if (!ok) count = 0u;
        p->pos = (lumi_u16)(p->pos + 1u);
        match(p, LUMI_TOK_KW_TIMES);
    } else {
        match(p, LUMI_TOK_KW_TIMES);
    }
    if (match(p, LUMI_TOK_KW_EVERY)) {
        lumi_u32 val;
        lumi_u32 mult;
        lumi_slice unit;
        val = 0u;
        unit = lumi_slice_from_parts(0, 0u);
        if (at_kind(p, LUMI_TOK_INT)) {
            val = lumi_parse_u32_slice(lumi_token_as_slice(cur(p)), &ok);
            if (!ok) val = 0u;
            p->pos = (lumi_u16)(p->pos + 1u);
        }
        if (lumi_token_is_word(cur(p)->kind)) {
            unit = lumi_token_as_slice(cur(p));
            p->pos = (lumi_u16)(p->pos + 1u);
        }
        mult = unit_to_ms(unit);
        if (mult == 0u) mult = 1u;
        if (val > 0xFFFFFFFFUL / mult) every_ms = 0xFFFFFFFFUL;
        else every_ms = val * mult;
    }
    skip_newlines(p);
    rc = parse_body(p, &body);
    if (rc != LUMI_OK) return rc;
    id = lumi_ast_new_node(p->ast, (lumi_u8)LUMI_NODE_STMT_REPEAT, &n);
    if (id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    n->as.repeat_.mode = mode;
    n->as.repeat_.count = count;
    n->as.repeat_.every_ms = every_ms;
    n->as.repeat_.body = lumi_list_builder_head(&body);
    *out_stmt = id;
    return LUMI_OK;
}

static int parse_stmt(lumi_parser* p, lumi_id* out_stmt)
{
    *out_stmt = LUMI_ID_NONE;
    skip_newlines(p);
    if (at_kind(p, LUMI_TOK_EOF) || is_body_close(p) || at_kind(p, LUMI_TOK_KW_ELSE)) return LUMI_OK;
    if (at_kind(p, LUMI_TOK_KW_NOTE)) return parse_rest_slice_stmt(p, (lumi_u8)LUMI_NODE_STMT_NOTE, out_stmt);
    if (at_kind(p, LUMI_TOK_KW_RETURN)) return parse_rest_slice_stmt(p, (lumi_u8)LUMI_NODE_STMT_RETURN, out_stmt);
    if (at_kind(p, LUMI_TOK_KW_GO)) return parse_go_stmt(p, out_stmt);
    if (at_kind(p, LUMI_TOK_KW_WAIT)) return parse_wait_stmt(p, out_stmt);
    if (at_kind(p, LUMI_TOK_KW_RESTART)) return parse_restart_stmt(p, out_stmt);
    if (at_kind(p, LUMI_TOK_KW_LET) || at_kind(p, LUMI_TOK_KW_SET)) return parse_set_stmt(p, out_stmt);
    if (at_kind(p, LUMI_TOK_KW_CALL)) return parse_call_stmt(p, out_stmt);
    if (at_kind(p, LUMI_TOK_KW_EMIT)) return parse_emit_stmt(p, out_stmt);
    if (at_kind(p, LUMI_TOK_KW_IF)) return parse_if_stmt(p, out_stmt);
    if (at_kind(p, LUMI_TOK_KW_WHILE)) return parse_while_stmt(p, out_stmt);
    if (at_kind(p, LUMI_TOK_KW_REPEAT)) return parse_repeat_stmt(p, out_stmt);
    if (lumi_token_is_word(cur(p)->kind)) return parse_cmd_stmt(p, out_stmt);
    p->warnings = (lumi_u16)(p->warnings + 1u);
    log_msg(p, LUMI_LOG_WARN, "parser: skipped unknown statement");
    if (p->mode == (lumi_u8)LUMI_PARSE_STRICT) return LUMI_ERR_PARSE;
    consume_to_line_end(p);
    return LUMI_OK;
}

int lumi_parse(lumi_parser* p)
{
    lumi_list_builder items;
    lumi_node* root;
    lumi_id root_id;
    int rc;
    lumi_id item;
    if (p == 0 || p->ast == 0) return LUMI_ERR_BAD_ARG;
    lumi_ast_reset(p->ast);
    root_id = lumi_ast_new_node(p->ast, (lumi_u8)LUMI_NODE_PROGRAM, &root);
    if (root_id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    lumi_list_builder_init(&items);
    skip_newlines(p);
    while (!at_kind(p, LUMI_TOK_EOF)) {
        item = LUMI_ID_NONE;
        if (at_kind(p, LUMI_TOK_KW_APP)) {
            rc = parse_app_header(p);
            if (rc != LUMI_OK) return rc;
        } else if (lumi_token_is_block_keyword(cur(p)->kind)) {
            rc = parse_block(p, &item);
            if (rc != LUMI_OK) return rc;
            rc = lumi_list_builder_push(p->ast, &items, item);
            if (rc != LUMI_OK) return rc;
        } else if (at_kind(p, LUMI_TOK_KW_WHEN) || at_kind(p, LUMI_TOK_KW_ON)) {
            rc = parse_event(p, &item);
            if (rc != LUMI_OK) return rc;
            rc = lumi_list_builder_push(p->ast, &items, item);
            if (rc != LUMI_OK) return rc;
        } else if (at_kind(p, LUMI_TOK_NEWLINE)) {
            skip_newlines(p);
        } else {
            p->warnings = (lumi_u16)(p->warnings + 1u);
            log_msg(p, LUMI_LOG_WARN, "parser: skipped top-level line");
            if (p->mode == (lumi_u8)LUMI_PARSE_STRICT) return LUMI_ERR_PARSE;
            consume_to_line_end(p);
        }
        skip_newlines(p);
    }
    root->as.program.items = lumi_list_builder_head(&items);
    p->ast->root = root_id;
    return LUMI_OK;
}
