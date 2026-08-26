#ifndef LUMI_AST_H
#define LUMI_AST_H

#include "lumi_token.h"
#include "lumi_config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum lumi_node_kind {
    LUMI_NODE_NONE = 0,
    LUMI_NODE_PROGRAM,
    LUMI_NODE_BLOCK,
    LUMI_NODE_EVENT,
    LUMI_NODE_ARG,
    LUMI_NODE_STMT_CMD,
    LUMI_NODE_STMT_GO,
    LUMI_NODE_STMT_WAIT,
    LUMI_NODE_STMT_IF,
    LUMI_NODE_STMT_WHILE,
    LUMI_NODE_STMT_REPEAT,
    LUMI_NODE_STMT_RESTART,
    LUMI_NODE_STMT_NOTE,
    LUMI_NODE_STMT_SET,
    LUMI_NODE_STMT_CALL,
    LUMI_NODE_STMT_RETURN,
    LUMI_NODE_STMT_EMIT
} lumi_node_kind;

typedef enum lumi_block_kind {
    LUMI_BLOCK_SCENE = 1,
    LUMI_BLOCK_SCREEN,
    LUMI_BLOCK_TASK,
    LUMI_BLOCK_FLOW,
    LUMI_BLOCK_FUNCTION
} lumi_block_kind;

typedef enum lumi_repeat_mode {
    LUMI_REPEAT_TIMES = 1,
    LUMI_REPEAT_FOREVER
} lumi_repeat_mode;

typedef enum lumi_set_mode {
    LUMI_SET_ASSIGN = 1,
    LUMI_SET_DECLARE
} lumi_set_mode;

typedef struct lumi_list_node {
    lumi_id item;
    lumi_id next;
} lumi_list_node;

typedef struct lumi_node {
    lumi_u8  kind;
    lumi_u8  flags;
    lumi_u16 pad0;
    union {
        struct {
            lumi_id items;
        } program;
        struct {
            lumi_u8    block_kind;
            lumi_slice name;
            lumi_id    body;
        } block;
        struct {
            lumi_slice spec;
            lumi_id    body;
        } event;
        struct {
            lumi_slice text;
        } arg;
        struct {
            lumi_slice verb;
            lumi_id    args;
            lumi_id    action;
        } cmd;
        struct {
            lumi_slice target;
        } go_;
        struct {
            lumi_u32 ms;
        } wait_;
        struct {
            lumi_slice cond;
            lumi_id    then_body;
            lumi_id    else_body;
        } if_;
        struct {
            lumi_slice cond;
            lumi_id    body;
        } while_;
        struct {
            lumi_u8  mode;
            lumi_u32 count;
            lumi_u32 every_ms;
            lumi_id  body;
        } repeat_;
        struct {
            lumi_slice text;
        } note_;
        struct {
            lumi_u8    mode;
            lumi_slice name;
            lumi_slice value;
        } set_;
        struct {
            lumi_slice target;
            lumi_id    args;
        } call_;
        struct {
            lumi_slice value;
        } return_;
        struct {
            lumi_slice event_name;
            lumi_id    args;
        } emit_;
    } as;
} lumi_node;

typedef struct lumi_ast {
    lumi_node*      nodes;
    lumi_u16        nodes_cap;
    lumi_u16        nodes_len;
    lumi_list_node* lists;
    lumi_u16        lists_cap;
    lumi_u16        lists_len;
    lumi_slice      app_name;
    lumi_id         root;
} lumi_ast;

typedef struct lumi_list_builder {
    lumi_id head;
    lumi_id tail;
} lumi_list_builder;

void    lumi_ast_init(lumi_ast* ast,
                      lumi_node* nodes_buf,
                      lumi_u16 nodes_cap,
                      lumi_list_node* list_buf,
                      lumi_u16 list_cap);
void    lumi_ast_reset(lumi_ast* ast);
lumi_id lumi_ast_new_node(lumi_ast* ast, lumi_u8 kind, lumi_node** out_ptr);
int     lumi_ast_new_arg(lumi_ast* ast, lumi_slice text, lumi_id* out_arg);

void    lumi_list_builder_init(lumi_list_builder* b);
int     lumi_list_builder_push(lumi_ast* ast, lumi_list_builder* b, lumi_id item);
lumi_id lumi_list_builder_head(const lumi_list_builder* b);

const char* lumi_block_kind_name(lumi_u8 block_kind);
const char* lumi_node_kind_name(lumi_u8 node_kind);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_AST_H */
