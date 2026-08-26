#include "lumi_symtab.h"

void lumi_symtab_init(lumi_symtab* st, lumi_symbol* items, lumi_u16 cap)
{
    st->items = items;
    st->cap = cap;
    st->len = 0u;
}

void lumi_symtab_reset(lumi_symtab* st)
{
    if (st != 0) st->len = 0u;
}

int lumi_symtab_find(const lumi_symtab* st, lumi_slice name, lumi_u8 kind, lumi_u16* out_index)
{
    lumi_u16 i;
    if (st == 0 || st->items == 0) return LUMI_ERR_BAD_ARG;
    for (i = 0u; i < st->len; i = (lumi_u16)(i + 1u)) {
        if (st->items[i].kind == kind && lumi_slice_eq(st->items[i].name, name)) {
            if (out_index != 0) *out_index = i;
            return LUMI_OK;
        }
    }
    return LUMI_ERR_NOT_FOUND;
}

int lumi_symtab_add(lumi_symtab* st, lumi_slice name, lumi_u8 kind, lumi_u8 type, lumi_id node, lumi_u16* out_index)
{
    lumi_u16 index;
    int rc;
    if (st == 0 || st->items == 0) return LUMI_ERR_BAD_ARG;
    rc = lumi_symtab_find(st, name, kind, &index);
    if (rc == LUMI_OK) {
        st->items[index].type = type;
        st->items[index].node = node;
        if (out_index != 0) *out_index = index;
        return LUMI_OK;
    }
    if (st->len >= st->cap) return LUMI_ERR_OOM;
    index = st->len;
    st->items[index].name = name;
    st->items[index].kind = kind;
    st->items[index].type = type;
    st->items[index].flags = 0u;
    st->items[index].node = node;
    st->items[index].aux = 0u;
    st->len = (lumi_u16)(st->len + 1u);
    if (out_index != 0) *out_index = index;
    return LUMI_OK;
}

int lumi_symtab_set_aux(lumi_symtab* st, lumi_slice name, lumi_u8 kind, lumi_u32 aux)
{
    lumi_u16 index;
    int rc;
    rc = lumi_symtab_find(st, name, kind, &index);
    if (rc != LUMI_OK) return rc;
    st->items[index].aux = aux;
    return LUMI_OK;
}

static int build_stmt(lumi_symtab* st, const lumi_ast* ast, lumi_id stmt)
{
    const lumi_node* n;
    lumi_id li;
    int rc;
    if (stmt == LUMI_ID_NONE) return LUMI_OK;
    n = &ast->nodes[stmt];
    if (n->kind == LUMI_NODE_STMT_SET) {
        if (!lumi_slice_is_empty(n->as.set_.name)) {
            rc = lumi_symtab_add(st, n->as.set_.name, (lumi_u8)LUMI_SYM_VAR, (lumi_u8)LUMI_TYPE_NONE, stmt, 0);
            if (rc != LUMI_OK) return rc;
        }
    } else if (n->kind == LUMI_NODE_STMT_IF) {
        li = n->as.if_.then_body;
        while (li != LUMI_ID_NONE) {
            rc = build_stmt(st, ast, ast->lists[li].item);
            if (rc != LUMI_OK) return rc;
            li = ast->lists[li].next;
        }
        li = n->as.if_.else_body;
        while (li != LUMI_ID_NONE) {
            rc = build_stmt(st, ast, ast->lists[li].item);
            if (rc != LUMI_OK) return rc;
            li = ast->lists[li].next;
        }
    } else if (n->kind == LUMI_NODE_STMT_WHILE) {
        li = n->as.while_.body;
        while (li != LUMI_ID_NONE) {
            rc = build_stmt(st, ast, ast->lists[li].item);
            if (rc != LUMI_OK) return rc;
            li = ast->lists[li].next;
        }
    } else if (n->kind == LUMI_NODE_STMT_REPEAT) {
        li = n->as.repeat_.body;
        while (li != LUMI_ID_NONE) {
            rc = build_stmt(st, ast, ast->lists[li].item);
            if (rc != LUMI_OK) return rc;
            li = ast->lists[li].next;
        }
    }
    return LUMI_OK;
}

static int build_list(lumi_symtab* st, const lumi_ast* ast, lumi_id list)
{
    lumi_id li;
    int rc;
    li = list;
    while (li != LUMI_ID_NONE) {
        const lumi_node* n;
        n = &ast->nodes[ast->lists[li].item];
        if (n->kind == LUMI_NODE_BLOCK) {
            rc = lumi_symtab_add(st, n->as.block.name, (lumi_u8)LUMI_SYM_BLOCK,
                                 (lumi_u8)LUMI_TYPE_BLOCK, ast->lists[li].item, 0);
            if (rc != LUMI_OK) return rc;
            rc = build_list(st, ast, n->as.block.body);
            if (rc != LUMI_OK) return rc;
        } else if (n->kind == LUMI_NODE_EVENT) {
            rc = lumi_symtab_add(st, n->as.event.spec, (lumi_u8)LUMI_SYM_EVENT,
                                 (lumi_u8)LUMI_TYPE_ACTION, ast->lists[li].item, 0);
            if (rc != LUMI_OK) return rc;
            rc = build_list(st, ast, n->as.event.body);
            if (rc != LUMI_OK) return rc;
        } else {
            rc = build_stmt(st, ast, ast->lists[li].item);
            if (rc != LUMI_OK) return rc;
        }
        li = ast->lists[li].next;
    }
    return LUMI_OK;
}

int lumi_symtab_build_from_ast(lumi_symtab* st, const lumi_ast* ast)
{
    const lumi_node* root;
    if (st == 0 || ast == 0 || ast->root == LUMI_ID_NONE) return LUMI_ERR_BAD_ARG;
    lumi_symtab_reset(st);
    root = &ast->nodes[ast->root];
    if (root->kind != LUMI_NODE_PROGRAM) return LUMI_ERR_PARSE;
    return build_list(st, ast, root->as.program.items);
}

const char* lumi_symbol_kind_name(lumi_u8 kind)
{
    switch (kind) {
        case LUMI_SYM_BLOCK: return "block";
        case LUMI_SYM_EVENT: return "event";
        case LUMI_SYM_VAR: return "var";
        case LUMI_SYM_COMMAND: return "command";
        case LUMI_SYM_TYPE: return "type";
        default: return "none";
    }
}
