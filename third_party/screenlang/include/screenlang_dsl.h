#ifndef SCREENLANG_DSL_H
#define SCREENLANG_DSL_H

#ifdef __cplusplus
extern "C" {
#endif

#define SLDSL_VERSION_MAJOR 0
#define SLDSL_VERSION_MINOR 5
#define SLDSL_VERSION_PATCH 0

#ifndef SLDSL_MAX_RULES
#define SLDSL_MAX_RULES 256
#endif
#ifndef SLDSL_MAX_SPECS
#define SLDSL_MAX_SPECS 192
#endif
#ifndef SLDSL_MAX_POSITIONALS
#define SLDSL_MAX_POSITIONALS 24
#endif
#ifndef SLDSL_MAX_PROPERTIES
#define SLDSL_MAX_PROPERTIES 256
#endif
#ifndef SLDSL_MAX_NODES
#define SLDSL_MAX_NODES 2048
#endif
#ifndef SLDSL_MAX_CLAUSES
#define SLDSL_MAX_CLAUSES 8192
#endif
#ifndef SLDSL_MAX_DIAGS
#define SLDSL_MAX_DIAGS 256
#endif
#ifndef SLDSL_MAX_SYMBOLS
#define SLDSL_MAX_SYMBOLS 1024
#endif
#ifndef SLDSL_MAX_BINDINGS
#define SLDSL_MAX_BINDINGS 2048
#endif
#ifndef SLDSL_MAX_INSTRUCTIONS
#define SLDSL_MAX_INSTRUCTIONS 12288
#endif
#ifndef SLDSL_NAME_SIZE
#define SLDSL_NAME_SIZE 48
#endif
#ifndef SLDSL_TEXT_SIZE
#define SLDSL_TEXT_SIZE 256
#endif
#ifndef SLDSL_LINE_SIZE
#define SLDSL_LINE_SIZE 2048
#endif
#ifndef SLDSL_IO_MAX_FILE_SIZE
#define SLDSL_IO_MAX_FILE_SIZE 262144
#endif
#ifndef SLDSL_MAX_INTERNED_STRINGS
#define SLDSL_MAX_INTERNED_STRINGS 1024
#endif
#ifndef SLDSL_INTERN_TEXT_SIZE
#define SLDSL_INTERN_TEXT_SIZE 256
#endif
#ifndef SLDSL_MAX_SCREEN_VARS
#define SLDSL_MAX_SCREEN_VARS 128
#endif
#ifndef SLDSL_MAX_ACTION_ARGS
#define SLDSL_MAX_ACTION_ARGS 16
#endif
#ifndef SLDSL_MAX_STYLES
#define SLDSL_MAX_STYLES 128
#endif
#ifndef SLDSL_MAX_STYLE_PROPERTIES
#define SLDSL_MAX_STYLE_PROPERTIES 1024
#endif
#ifndef SLDSL_MAX_LAYOUT_BOXES
#define SLDSL_MAX_LAYOUT_BOXES 2048
#endif

#define SLDSL_OK 0
#define SLDSL_ERR (-1)
#define SLDSL_ERR_CAPACITY (-2)
#define SLDSL_ERR_PARSE (-3)
#define SLDSL_ERR_IO (-4)

#define SLDSL_TRUE 1
#define SLDSL_FALSE 0

#define SLDSL_CHILDREN_UNKNOWN (-1)
#define SLDSL_CHILDREN_NONE 0
#define SLDSL_CHILDREN_ONE 1
#define SLDSL_CHILDREN_MANY 2

#define SLDSL_CONDITION_UNKNOWN_TRUE 0
#define SLDSL_CONDITION_UNKNOWN_FALSE 1

#define SLDSL_COOK_HEADER_SIZE 32
#define SLDSL_COOK_NODE_REC_SIZE 568
#define SLDSL_COOK_CLAUSE_REC_SIZE 320
#define SLDSL_COOK_MAX_BINARY_SIZE (SLDSL_COOK_HEADER_SIZE + (SLDSL_MAX_NODES * SLDSL_COOK_NODE_REC_SIZE) + (SLDSL_MAX_CLAUSES * SLDSL_COOK_CLAUSE_REC_SIZE) + (SLDSL_MAX_INSTRUCTIONS * 16))

typedef void (*SlDslEmitFn)(void *user, const char *text);

typedef enum SlDslRuleKind {
    SLDSL_RULE_INVALID = 0,
    SLDSL_RULE_STMT,
    SLDSL_RULE_SCREEN_HEADER_PROP,
    SLDSL_RULE_STYLE_HEADER_PROP,
    SLDSL_RULE_RUNTIME_CLAUSE
} SlDslRuleKind;

typedef enum SlDslNodeKind {
    SLDSL_NODE_INVALID = 0,
    SLDSL_NODE_ROOT,
    SLDSL_NODE_SCREEN,
    SLDSL_NODE_STYLE,
    SLDSL_NODE_TRANSLATE,
    SLDSL_NODE_STMT,
    SLDSL_NODE_PROP,
    SLDSL_NODE_IF,
    SLDSL_NODE_ELIF,
    SLDSL_NODE_ELSE,
    SLDSL_NODE_SHOWIF,
    SLDSL_NODE_FOR,
    SLDSL_NODE_ON,
    SLDSL_NODE_USE,
    SLDSL_NODE_TRANSCLUDE,
    SLDSL_NODE_DEFAULT,
    SLDSL_NODE_HAS,
    SLDSL_NODE_PYTHON,
    SLDSL_NODE_RAW
} SlDslNodeKind;

typedef enum SlDslDiagLevel {
    SLDSL_DIAG_INFO = 0,
    SLDSL_DIAG_WARNING = 1,
    SLDSL_DIAG_ERROR = 2
} SlDslDiagLevel;

typedef enum SlDslTokenKind {
    SLDSL_TOK_INVALID = 0,
    SLDSL_TOK_END,
    SLDSL_TOK_EOL,
    SLDSL_TOK_NAME,
    SLDSL_TOK_TEXT,
    SLDSL_TOK_NUMBER,
    SLDSL_TOK_COLON,
    SLDSL_TOK_EQUAL,
    SLDSL_TOK_LPAREN,
    SLDSL_TOK_RPAREN,
    SLDSL_TOK_SYMBOL
} SlDslTokenKind;

typedef enum SlDslValueKind {
    SLDSL_VALUE_NONE = 0,
    SLDSL_VALUE_INT,
    SLDSL_VALUE_BOOL,
    SLDSL_VALUE_TEXT,
    SLDSL_VALUE_NAME
} SlDslValueKind;

typedef enum SlDslSymbolKind {
    SLDSL_SYMBOL_NONE = 0,
    SLDSL_SYMBOL_SCREEN,
    SLDSL_SYMBOL_STYLE,
    SLDSL_SYMBOL_STMT,
    SLDSL_SYMBOL_PROP,
    SLDSL_SYMBOL_RUNTIME,
    SLDSL_SYMBOL_PARAM,
    SLDSL_SYMBOL_VARIABLE,
    SLDSL_SYMBOL_ACTION
} SlDslSymbolKind;

typedef enum SlDslOpcode {
    SLDSL_OP_INVALID = 0,
    SLDSL_OP_NODE_BEGIN,
    SLDSL_OP_CLAUSE,
    SLDSL_OP_NODE_END,
    SLDSL_OP_HALT,
    SLDSL_OP_SCREEN_BEGIN,
    SLDSL_OP_SCREEN_END,
    SLDSL_OP_DISPLAYABLE_BEGIN,
    SLDSL_OP_DISPLAYABLE_END,
    SLDSL_OP_PROP_SET,
    SLDSL_OP_IF_BEGIN,
    SLDSL_OP_IF_END,
    SLDSL_OP_ELIF_BEGIN,
    SLDSL_OP_ELIF_END,
    SLDSL_OP_ELSE_BEGIN,
    SLDSL_OP_ELSE_END,
    SLDSL_OP_SHOWIF_BEGIN,
    SLDSL_OP_SHOWIF_END,
    SLDSL_OP_FOR_BEGIN,
    SLDSL_OP_FOR_END,
    SLDSL_OP_USE,
    SLDSL_OP_DEFAULT,
    SLDSL_OP_ACTION
} SlDslOpcode;

typedef struct SlDslApi {
    int version_major;
    int version_minor;
    int version_patch;
    int ast_node_size;
    int clause_size;
} SlDslApi;

typedef struct SlDslSpan {
    int offset;
    int length;
    int line;
    int column;
} SlDslSpan;

typedef struct SlDslToken {
    int kind;
    SlDslSpan span;
    char text[SLDSL_TEXT_SIZE];
} SlDslToken;

typedef struct SlDslLexer {
    const char *source;
    int offset;
    int line;
    int column;
} SlDslLexer;

typedef struct SlDslRule {
    char name[SLDSL_NAME_SIZE];
    int kind;
    int singleton;
    int builtin;
    int defined_file_index;
} SlDslRule;

typedef struct SlDslStmtSpec {
    char name[SLDSL_NAME_SIZE];
    int builtin;
    int defined_file_index;
    int is_displayable;
    int children_mode;
    int positional_count;
    char positional[SLDSL_MAX_POSITIONALS][SLDSL_NAME_SIZE];
    int property_count;
    char properties[SLDSL_MAX_PROPERTIES][SLDSL_NAME_SIZE];
} SlDslStmtSpec;

typedef struct SlDslRegistry {
    SlDslRule rules[SLDSL_MAX_RULES];
    int rule_count;
    SlDslStmtSpec specs[SLDSL_MAX_SPECS];
    int spec_count;
} SlDslRegistry;

typedef struct SlDslClause {
    int node_index;
    int next_clause;
    char key[SLDSL_NAME_SIZE];
    char value[SLDSL_TEXT_SIZE];
    int line;
    int column;
} SlDslClause;

typedef struct SlDslNode {
    int kind;
    int parent;
    int first_child;
    int last_child;
    int next_sibling;
    int depth;
    int line;
    int column;
    int has_block;
    int stable_id;
    int spec_index;
    char head[SLDSL_TEXT_SIZE];
    char tail[SLDSL_TEXT_SIZE];
    int first_clause;
    int last_clause;
    int clause_count;
} SlDslNode;

typedef struct SlDslAst {
    SlDslNode nodes[SLDSL_MAX_NODES];
    int node_count;
    SlDslClause clauses[SLDSL_MAX_CLAUSES];
    int clause_count;
} SlDslAst;

typedef struct SlDslDiag {
    int level;
    int line;
    int column;
    char message[SLDSL_TEXT_SIZE];
} SlDslDiag;

typedef struct SlDslDiagList {
    SlDslDiag diags[SLDSL_MAX_DIAGS];
    int diag_count;
    int error_count;
    int warning_count;
} SlDslDiagList;

typedef enum SlDslParseMode {
    SLDSL_PARSE_INDENTED = 0,
    SLDSL_PARSE_DECLARATIVE = 1,
    SLDSL_PARSE_AUTO = 2,
    SLDSL_PARSE_HYBRID = 3
} SlDslParseMode;

typedef enum SlDslUnknownConditionPolicy {
    SLDSL_UNKNOWN_CONDITION_TRUE = 0,
    SLDSL_UNKNOWN_CONDITION_FALSE = 1
} SlDslUnknownConditionPolicy;

typedef struct SlDslParseOptions {
    int strict_unknown_statement;
    int strict_unknown_property;
    int strict_repeated_property;
    int strict_children_mode;
    int allow_raw_lines;
    int parse_mode;
    int max_line_length;
    int strict_no_python;
    int strict_portable_actions;
    int strict_simple_conditions;
} SlDslParseOptions;

typedef struct SlDslArena {
    unsigned char *base;
    int capacity;
    int used;
    int peak;
} SlDslArena;

typedef struct SlDslAlloc {
    SlDslArena *arena;
    int last_status;
} SlDslAlloc;

typedef struct SlDslValue {
    int kind;
    int int_value;
    char text[SLDSL_TEXT_SIZE];
} SlDslValue;

typedef struct SlDslSymbol {
    char name[SLDSL_NAME_SIZE];
    int kind;
    int index;
} SlDslSymbol;

typedef struct SlDslSymtab {
    SlDslSymbol symbols[SLDSL_MAX_SYMBOLS];
    int symbol_count;
} SlDslSymtab;

typedef struct SlDslPolySym {
    int symbol_index;
    int primary_kind;
    int alt_kind;
    int payload;
} SlDslPolySym;

typedef struct SlDslBinding {
    int node_index;
    int symbol_index;
    int kind;
} SlDslBinding;

typedef struct SlDslBindTable {
    SlDslBinding bindings[SLDSL_MAX_BINDINGS];
    int binding_count;
    SlDslSymtab symtab;
} SlDslBindTable;

typedef struct SlDslInstruction {
    int opcode;
    int a;
    int b;
    int c;
} SlDslInstruction;

typedef struct SlDslProgram {
    SlDslInstruction code[SLDSL_MAX_INSTRUCTIONS];
    int code_count;
} SlDslProgram;

typedef struct SlDslScreenVar {
    char name[SLDSL_NAME_SIZE];
    char value[SLDSL_TEXT_SIZE];
    int is_set;
} SlDslScreenVar;

typedef struct SlDslScreenVars {
    SlDslScreenVar vars[SLDSL_MAX_SCREEN_VARS];
    int var_count;
} SlDslScreenVars;

typedef struct SlDslAction {
    char name[SLDSL_NAME_SIZE];
    char args[SLDSL_TEXT_SIZE];
    int arg_count;
    char arg_keys[SLDSL_MAX_ACTION_ARGS][SLDSL_NAME_SIZE];
    char arg_values[SLDSL_MAX_ACTION_ARGS][SLDSL_TEXT_SIZE];
} SlDslAction;

typedef struct SlDslActionDispatch {
    SlDslScreenVars *screen_vars;
    int update_screen_vars;
    int (*dispatch)(void *user, const SlDslAction *action, const SlDslAst *ast, int node_index, const char *owner, const char *expr);
    void *user;
} SlDslActionDispatch;

typedef struct SlDslStyleProperty {
    int style_index;
    char key[SLDSL_NAME_SIZE];
    char value[SLDSL_TEXT_SIZE];
} SlDslStyleProperty;

typedef struct SlDslStyleEntry {
    char name[SLDSL_NAME_SIZE];
    char parent[SLDSL_NAME_SIZE];
    int node_index;
    int first_property;
    int property_count;
} SlDslStyleEntry;

typedef struct SlDslStyleTable {
    SlDslStyleEntry styles[SLDSL_MAX_STYLES];
    int style_count;
    SlDslStyleProperty properties[SLDSL_MAX_STYLE_PROPERTIES];
    int property_count;
} SlDslStyleTable;

typedef struct SlDslRect {
    int x;
    int y;
    int w;
    int h;
} SlDslRect;

typedef struct SlDslLayoutBox {
    int node_index;
    int parent_index;
    char kind[SLDSL_NAME_SIZE];
    int x;
    int y;
    int w;
    int h;
} SlDslLayoutBox;

typedef struct SlDslLayout {
    SlDslLayoutBox boxes[SLDSL_MAX_LAYOUT_BOXES];
    int box_count;
} SlDslLayout;

typedef struct SlDslLayoutOptions {
    int root_x;
    int root_y;
    int root_w;
    int root_h;
    int default_w;
    int default_h;
    int text_w;
    int text_h;
    int button_w;
    int button_h;
    int bar_w;
    int bar_h;
} SlDslLayoutOptions;

typedef struct SlDslVmCallbacks {
    void (*node_begin)(void *user, const SlDslAst *ast, int node_index);
    void (*clause)(void *user, const SlDslAst *ast, int clause_index);
    void (*node_end)(void *user, const SlDslAst *ast, int node_index);
    void (*screen_begin)(void *user, const SlDslAst *ast, int node_index);
    void (*screen_end)(void *user, const SlDslAst *ast, int node_index);
    void (*displayable_begin)(void *user, const SlDslAst *ast, int node_index);
    void (*displayable_end)(void *user, const SlDslAst *ast, int node_index);
    void (*property)(void *user, const SlDslAst *ast, int clause_index);
    void (*control_begin)(void *user, const SlDslAst *ast, int node_index);
    void (*control_end)(void *user, const SlDslAst *ast, int node_index);
    void (*use_screen)(void *user, const SlDslAst *ast, int node_index);
    void (*default_var)(void *user, const SlDslAst *ast, int node_index);
    void (*action)(void *user, const SlDslAst *ast, int clause_index);
} SlDslVmCallbacks;

typedef struct SlDslUiCallbacks {
    void (*screen_begin)(void *user, const SlDslAst *ast, int node_index, const char *name, const char *params);
    void (*screen_end)(void *user, const SlDslAst *ast, int node_index, const char *name);
    void (*displayable_begin)(void *user, const SlDslAst *ast, int node_index, const char *name);
    void (*displayable_end)(void *user, const SlDslAst *ast, int node_index, const char *name);
    void (*property)(void *user, const SlDslAst *ast, int node_index, const char *key, const char *value);
    void (*default_var)(void *user, const SlDslAst *ast, int node_index, const char *name, const char *value);
    void (*use_screen)(void *user, const SlDslAst *ast, int node_index, const char *target, int has_block);
    void (*condition_begin)(void *user, const SlDslAst *ast, int node_index, const char *kind, const char *expr, int active);
    void (*condition_end)(void *user, const SlDslAst *ast, int node_index, const char *kind, const char *expr, int active);
    void (*action)(void *user, const SlDslAst *ast, int node_index, const char *owner, const char *action_expr);
    int (*dispatch_action)(void *user, const SlDslAst *ast, int node_index, const char *owner, const char *action_expr, const SlDslAction *action);
} SlDslUiCallbacks;

typedef struct SlDslEvalCallbacks {
    int unknown_condition_policy;
    int (*eval_bool)(void *user, const char *expr, const SlDslAst *ast, int node_index);
    int (*eval_for_count)(void *user, const char *var_name, const char *iter_expr, const SlDslAst *ast, int node_index);
    void (*set_loop_index)(void *user, const char *var_name, const char *iter_expr, int index, int count);
    void (*default_var)(void *user, const char *name, const char *value_expr);
} SlDslEvalCallbacks;

typedef struct SlDslRuntime {
    const SlDslAst *ast;
    const SlDslProgram *program;
    const SlDslEvalCallbacks *eval_callbacks;
    void *eval_user;
    int pc;
    int status;
} SlDslRuntime;

typedef struct SlDslStringTable {
    char strings[SLDSL_MAX_INTERNED_STRINGS][SLDSL_INTERN_TEXT_SIZE];
    int string_count;
} SlDslStringTable;

typedef struct SlDslHotReload {
    SlDslAst staged_ast;
    SlDslProgram staged_program;
    int has_staged;
    int last_status;
} SlDslHotReload;

typedef struct SlDslWarper {
    SlDslRegistry registry;
    SlDslParseOptions options;
} SlDslWarper;

const SlDslApi *sldsl_api(void);
void sldsl_parse_options_default(SlDslParseOptions *options);
void sldsl_parse_options_renpy_subset(SlDslParseOptions *options);
int sldsl_action_is_portable(const char *expr);
int sldsl_condition_is_simple(const char *expr);
int sldsl_parse_and_validate(const SlDslRegistry *registry, const char *source, const char *source_name, const SlDslParseOptions *options, SlDslAst *ast, SlDslDiagList *diags);
int sldsl_parse_source_ex(const SlDslRegistry *registry, const char *source, const char *source_name, int parse_mode, const SlDslParseOptions *options, SlDslAst *ast, SlDslDiagList *diags);

void sldsl_span_set(SlDslSpan *span, int offset, int length, int line, int column);
int sldsl_span_end(const SlDslSpan *span);

const char *sldsl_token_kind_name(int kind);
void sldsl_token_clear(SlDslToken *token);

void sldsl_lexer_init(SlDslLexer *lexer, const char *source);
int sldsl_lexer_next(SlDslLexer *lexer, SlDslToken *token);

void sldsl_registry_init(SlDslRegistry *registry);
void sldsl_registry_init_builtins(SlDslRegistry *registry);
int sldsl_register_statement(SlDslRegistry *registry, const char *name, int children_mode, int builtin, int defined_file_index);
int sldsl_register_displayable(SlDslRegistry *registry, const char *name, int children_mode, int builtin, int defined_file_index);
int sldsl_register_screen_header_prop(SlDslRegistry *registry, const char *name, int singleton, int builtin, int defined_file_index);
int sldsl_register_style_header_prop(SlDslRegistry *registry, const char *name, int singleton, int builtin, int defined_file_index);
int sldsl_register_runtime_clause(SlDslRegistry *registry, const char *name, int singleton, int builtin, int defined_file_index);
SlDslStmtSpec *sldsl_ensure_spec(SlDslRegistry *registry, const char *name, int builtin, int defined_file_index);
const SlDslStmtSpec *sldsl_find_spec(const SlDslRegistry *registry, const char *name);
int sldsl_find_rule(const SlDslRegistry *registry, int kind, const char *name);
int sldsl_spec_add_positional(SlDslRegistry *registry, const char *stmt_name, const char *name);
int sldsl_spec_add_property(SlDslRegistry *registry, const char *stmt_name, const char *name);
int sldsl_spec_add_property_group(SlDslRegistry *registry, const char *stmt_name, const char *group, const char *prefix);
int sldsl_spec_copy_properties(SlDslRegistry *registry, const char *stmt_name, const char *other_stmt_name);
int sldsl_spec_has_property(const SlDslStmtSpec *spec, const char *name);

void sldsl_ast_init(SlDslAst *ast);
int sldsl_ast_add_node(SlDslAst *ast, int kind, int parent, const char *head, const char *tail, int line, int column, int has_block);
int sldsl_ast_add_clause(SlDslAst *ast, int node_index, const char *key, const char *value, int line, int column);
const char *sldsl_node_kind_name(int kind);

void sldsl_diag_init(SlDslDiagList *diags);
void sldsl_diag_add(SlDslDiagList *diags, int level, int line, int column, const char *message);
void sldsl_dump_diags(const SlDslDiagList *diags, SlDslEmitFn emit, void *user);

int sldsl_parse_source(const SlDslRegistry *registry, const char *source, const char *source_name, const SlDslParseOptions *options, SlDslAst *ast, SlDslDiagList *diags);
int sldsl_validate_ast(const SlDslRegistry *registry, const SlDslAst *ast, const SlDslParseOptions *options, SlDslDiagList *diags);

void sldsl_dump_ast(const SlDslRegistry *registry, const SlDslAst *ast, SlDslEmitFn emit, void *user);
void sldsl_dump_ast_jsonlike(const SlDslAst *ast, SlDslEmitFn emit, void *user);
void sldsl_dump_registry(const SlDslRegistry *registry, SlDslEmitFn emit, void *user);

void sldsl_arena_init(SlDslArena *arena, unsigned char *buffer, int capacity);
void sldsl_arena_reset(SlDslArena *arena);
void *sldsl_arena_push(SlDslArena *arena, int size, int align);
void sldsl_alloc_init(SlDslAlloc *alloc, SlDslArena *arena);
void *sldsl_alloc_take(SlDslAlloc *alloc, int size, int align);

void sldsl_value_none(SlDslValue *value);
void sldsl_value_int(SlDslValue *value, int n);
void sldsl_value_bool(SlDslValue *value, int b);
void sldsl_value_text(SlDslValue *value, const char *text, int kind);

void sldsl_string_table_init(SlDslStringTable *table);
int sldsl_string_table_find(const SlDslStringTable *table, const char *text);
int sldsl_string_table_intern(SlDslStringTable *table, const char *text);

void sldsl_symtab_init(SlDslSymtab *symtab);
int sldsl_symtab_find(const SlDslSymtab *symtab, const char *name, int kind);
int sldsl_symtab_add(SlDslSymtab *symtab, const char *name, int kind, int index);
void sldsl_polysym_set(SlDslPolySym *poly, int symbol_index, int primary_kind, int alt_kind, int payload);

void sldsl_bind_table_init(SlDslBindTable *table);
int sldsl_bind_ast(const SlDslRegistry *registry, const SlDslAst *ast, SlDslBindTable *table, SlDslDiagList *diags);

const char *sldsl_opcode_name(int opcode);
void sldsl_program_init(SlDslProgram *program);
int sldsl_program_emit(SlDslProgram *program, int opcode, int a, int b, int c);
int sldsl_bytecode_compile_ast(const SlDslAst *ast, SlDslProgram *program);
void sldsl_dump_program(const SlDslProgram *program, SlDslEmitFn emit, void *user);
int sldsl_program_serialize_binary(const SlDslProgram *program, unsigned char *buffer, int capacity, int *out_size);
int sldsl_program_deserialize_binary(const unsigned char *buffer, int size, SlDslProgram *program);

void sldsl_runtime_init(SlDslRuntime *runtime, const SlDslAst *ast, const SlDslProgram *program);
void sldsl_runtime_set_eval_callbacks(SlDslRuntime *runtime, const SlDslEvalCallbacks *callbacks, void *user);
int sldsl_vm_run(SlDslRuntime *runtime, const SlDslVmCallbacks *callbacks, void *user);
int sldsl_runtime_dump_run(const SlDslAst *ast, const SlDslProgram *program, SlDslEmitFn emit, void *user);
int sldsl_execute_ui(const SlDslAst *ast, const SlDslUiCallbacks *ui, void *ui_user, const SlDslEvalCallbacks *eval, void *eval_user);

void sldsl_screen_vars_init(SlDslScreenVars *vars);
int sldsl_screen_vars_find(const SlDslScreenVars *vars, const char *name);
const char *sldsl_screen_vars_get(const SlDslScreenVars *vars, const char *name, const char *fallback);
int sldsl_screen_vars_set(SlDslScreenVars *vars, const char *name, const char *value);
int sldsl_screen_vars_apply_default(SlDslScreenVars *vars, const char *name, const char *value);

void sldsl_action_clear(SlDslAction *action);
int sldsl_action_parse(const char *expr, SlDslAction *action);
int sldsl_action_dispatch_expr(SlDslActionDispatch *dispatch, const SlDslAst *ast, int node_index, const char *owner, const char *expr);

void sldsl_style_table_init(SlDslStyleTable *table);
int sldsl_style_table_build(const SlDslAst *ast, SlDslStyleTable *table, SlDslDiagList *diags);
int sldsl_style_table_find(const SlDslStyleTable *table, const char *name);
const char *sldsl_style_table_get(const SlDslStyleTable *table, const char *style_name, const char *key, const char *fallback);
void sldsl_dump_style_table(const SlDslStyleTable *table, SlDslEmitFn emit, void *user);

void sldsl_layout_options_default(SlDslLayoutOptions *options);
void sldsl_layout_init(SlDslLayout *layout);
int sldsl_layout_resolve(const SlDslAst *ast, int root_node, const SlDslLayoutOptions *options, SlDslLayout *layout);
void sldsl_dump_layout(const SlDslLayout *layout, SlDslEmitFn emit, void *user);

int sldsl_cooked_serialize_binary(const SlDslAst *ast, const SlDslProgram *program, unsigned char *buffer, int capacity, int *out_size);
int sldsl_cooked_deserialize_binary(const unsigned char *buffer, int size, SlDslAst *ast, SlDslProgram *program);
int sldsl_cook_source_binary(const SlDslRegistry *registry, const char *source, const SlDslParseOptions *options, unsigned char *buffer, int capacity, int *out_size, SlDslDiagList *diags);

int sldsl_transpile_renpy(const SlDslAst *ast, SlDslEmitFn emit, void *user);
int sldsl_build_default_registry(SlDslRegistry *registry);
int sldsl_build_program(const SlDslRegistry *registry, const char *source, const SlDslParseOptions *options, SlDslAst *ast, SlDslProgram *program, SlDslDiagList *diags);
void sldsl_hot_reload_init(SlDslHotReload *hot);
int sldsl_hot_reload_try(const SlDslRegistry *registry, const char *source, const SlDslParseOptions *options, SlDslAst *active_ast, SlDslProgram *active_program, SlDslDiagList *diags, SlDslHotReload *hot);
int sldsl_fuzz_smoke(int iterations, SlDslEmitFn emit, void *user);

void sldsl_warper_init(SlDslWarper *warper);
int sldsl_warper_parse(SlDslWarper *warper, const char *source, const char *source_name, SlDslAst *ast, SlDslDiagList *diags);

int sldsl_io_read_all(const char *path, char *buffer, int capacity, int *out_len);
int sldsl_io_write_all(int fd, const char *text);
int sldsl_io_write_file_binary(const char *path, const unsigned char *buffer, int size);

#ifdef __cplusplus
}
#endif

#endif
