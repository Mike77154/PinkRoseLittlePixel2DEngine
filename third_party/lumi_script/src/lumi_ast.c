#include "lumi_ast.h"

void lumi_ast_init(lumi_ast* ast,
                   lumi_node* nodes_buf,
                   lumi_u16 nodes_cap,
                   lumi_list_node* list_buf,
                   lumi_u16 list_cap)
{
    ast->nodes = nodes_buf;
    ast->nodes_cap = nodes_cap;
    ast->lists = list_buf;
    ast->lists_cap = list_cap;
    lumi_ast_reset(ast);
}

void lumi_ast_reset(lumi_ast* ast)
{
    ast->nodes_len = 0u;
    ast->lists_len = 0u;
    ast->app_name.ptr = 0;
    ast->app_name.len = 0u;
    ast->root = LUMI_ID_NONE;
}

lumi_id lumi_ast_new_node(lumi_ast* ast, lumi_u8 kind, lumi_node** out_ptr)
{
    lumi_id id;
    lumi_node* n;
    if (ast == 0 || ast->nodes == 0) return LUMI_ID_NONE;
    if (ast->nodes_len >= ast->nodes_cap) return LUMI_ID_NONE;
    id = ast->nodes_len;
    n = &ast->nodes[id];
    lumi_mem_zero(n, (lumi_u32)sizeof(lumi_node));
    n->kind = kind;
    ast->nodes_len = (lumi_u16)(ast->nodes_len + 1u);
    if (out_ptr != 0) *out_ptr = n;
    return id;
}

int lumi_ast_new_arg(lumi_ast* ast, lumi_slice text, lumi_id* out_arg)
{
    lumi_node* n;
    lumi_id id;
    id = lumi_ast_new_node(ast, (lumi_u8)LUMI_NODE_ARG, &n);
    if (id == LUMI_ID_NONE) return LUMI_ERR_OOM;
    n->as.arg.text = text;
    if (out_arg != 0) *out_arg = id;
    return LUMI_OK;
}

void lumi_list_builder_init(lumi_list_builder* b)
{
    b->head = LUMI_ID_NONE;
    b->tail = LUMI_ID_NONE;
}

int lumi_list_builder_push(lumi_ast* ast, lumi_list_builder* b, lumi_id item)
{
    lumi_id id;
    if (ast == 0 || b == 0) return LUMI_ERR_BAD_ARG;
    if (ast->lists_len >= ast->lists_cap) return LUMI_ERR_OOM;
    id = ast->lists_len;
    ast->lists[id].item = item;
    ast->lists[id].next = LUMI_ID_NONE;
    ast->lists_len = (lumi_u16)(ast->lists_len + 1u);
    if (b->head == LUMI_ID_NONE) {
        b->head = id;
        b->tail = id;
    } else {
        ast->lists[b->tail].next = id;
        b->tail = id;
    }
    return LUMI_OK;
}

lumi_id lumi_list_builder_head(const lumi_list_builder* b)
{
    if (b == 0) return LUMI_ID_NONE;
    return b->head;
}

const char* lumi_block_kind_name(lumi_u8 block_kind)
{
    switch (block_kind) {
        case LUMI_BLOCK_SCENE: return "scene";
        case LUMI_BLOCK_SCREEN: return "screen";
        case LUMI_BLOCK_TASK: return "task";
        case LUMI_BLOCK_FLOW: return "flow";
        case LUMI_BLOCK_FUNCTION: return "function";
        default: return "block";
    }
}

const char* lumi_node_kind_name(lumi_u8 node_kind)
{
    switch (node_kind) {
        case LUMI_NODE_NONE: return "none";
        case LUMI_NODE_PROGRAM: return "program";
        case LUMI_NODE_BLOCK: return "block";
        case LUMI_NODE_EVENT: return "event";
        case LUMI_NODE_ARG: return "arg";
        case LUMI_NODE_STMT_CMD: return "cmd";
        case LUMI_NODE_STMT_GO: return "go";
        case LUMI_NODE_STMT_WAIT: return "wait";
        case LUMI_NODE_STMT_IF: return "if";
        case LUMI_NODE_STMT_WHILE: return "while";
        case LUMI_NODE_STMT_REPEAT: return "repeat";
        case LUMI_NODE_STMT_RESTART: return "restart";
        case LUMI_NODE_STMT_NOTE: return "note";
        case LUMI_NODE_STMT_SET: return "set";
        case LUMI_NODE_STMT_CALL: return "call";
        case LUMI_NODE_STMT_RETURN: return "return";
        case LUMI_NODE_STMT_EMIT: return "emit";
        default: return "unknown";
    }
}
