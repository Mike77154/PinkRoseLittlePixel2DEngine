#ifndef GM_ROOM_YY_ORDER_PATCHER_H
#define GM_ROOM_YY_ORDER_PATCHER_H

#include <stdio.h>

#ifndef GMYY_TEXT_CAP
#define GMYY_TEXT_CAP 256
#endif

#ifndef GMYY_ERR_CAP
#define GMYY_ERR_CAP 256
#endif

#ifndef GMYY_NAME_CAP
#define GMYY_NAME_CAP 96
#endif

#ifndef GMYY_PATH_CAP
#define GMYY_PATH_CAP 192
#endif

#ifndef GMYY_TYPE_CAP
#define GMYY_TYPE_CAP 64
#endif

#ifndef GMYY_MAX_LAYERS
#define GMYY_MAX_LAYERS 512
#endif

#ifndef GMYY_MAX_INSTANCES
#define GMYY_MAX_INSTANCES 8192
#endif

#ifndef GMYY_MAX_RECURSION
#define GMYY_MAX_RECURSION 128
#endif

#ifndef GMYY_LOOKAHEAD_CAP
#define GMYY_LOOKAHEAD_CAP 4
#endif

#ifndef GMYY_MAX_PATCHES
#define GMYY_MAX_PATCHES 256
#endif

#ifndef GMYY_SCRIPT_LINE_CAP
#define GMYY_SCRIPT_LINE_CAP 1024
#endif

typedef long gm_fix;

enum gm_tok_kind {
    GM_TOK_ERROR = -1,
    GM_TOK_EOF = 0,
    GM_TOK_LBRACE,
    GM_TOK_RBRACE,
    GM_TOK_LBRACKET,
    GM_TOK_RBRACKET,
    GM_TOK_COLON,
    GM_TOK_COMMA,
    GM_TOK_STRING,
    GM_TOK_NUMBER,
    GM_TOK_TRUE,
    GM_TOK_FALSE,
    GM_TOK_NULL
};

enum gm_src_kind {
    GM_SRC_NONE = 0,
    GM_SRC_FILE,
    GM_SRC_MEMORY
};

enum gm_yy_style {
    GM_YY_STYLE_UNKNOWN = 0,
    GM_YY_STYLE_OLD,
    GM_YY_STYLE_NEW
};

enum gm_patch_kind {
    GM_PATCH_NONE = 0,
    GM_PATCH_ROOM_NAME,
    GM_PATCH_ROOM_SIZE,
    GM_PATCH_ROOM_PERSISTENT,
    GM_PATCH_LAYER_RENAME,
    GM_PATCH_LAYER_DEPTH,
    GM_PATCH_LAYER_VISIBLE,
    GM_PATCH_LAYER_DELETE,
    GM_PATCH_LAYER_ADD_ROOT,
    GM_PATCH_LAYER_ADD_CHILD,
    GM_PATCH_LAYER_REPARENT,
    GM_PATCH_LAYER_REROOT,
    GM_PATCH_LAYER_BEFORE,
    GM_PATCH_LAYER_AFTER,
    GM_PATCH_LAYER_FIRST,
    GM_PATCH_LAYER_LAST,
    GM_PATCH_INSTANCE_RENAME,
    GM_PATCH_INSTANCE_BEFORE,
    GM_PATCH_INSTANCE_AFTER,
    GM_PATCH_INSTANCE_FIRST,
    GM_PATCH_INSTANCE_LAST,
    GM_PATCH_INSTANCE_MOVE,
    GM_PATCH_INSTANCE_OBJECT,
    GM_PATCH_INSTANCE_DELETE,
    GM_PATCH_INSTANCE_ADD,
    GM_PATCH_INSTANCE_RELAYER
};

typedef struct gm_resource_ref {
    char name[GMYY_NAME_CAP];
    char path[GMYY_PATH_CAP];
} gm_resource_ref;

typedef struct gm_room_instance {
    char name[GMYY_NAME_CAP];
    gm_resource_ref object_ref;
    gm_fix x;
    gm_fix y;
    int layer_index;
} gm_room_instance;

typedef struct gm_room_layer {
    char name[GMYY_NAME_CAP];
    char type[GMYY_TYPE_CAP];
    long depth;
    int visible;
    int first_instance;
    int instance_count;
    int parent_index;
} gm_room_layer;

typedef struct gm_room {
    char name[GMYY_NAME_CAP];
    long width;
    long height;
    int persistent;
    int layer_count;
    int instance_count;
    int source_style;
    gm_room_layer layers[GMYY_MAX_LAYERS];
    gm_room_instance instances[GMYY_MAX_INSTANCES];
} gm_room;

typedef struct gm_src {
    int kind;
    FILE *fp;
    const unsigned char *cur;
    const unsigned char *end;
    int look[GMYY_LOOKAHEAD_CAP];
    int look_count;
} gm_src;

typedef struct gm_room_parser {
    gm_src src;
    long line;
    long col;
    int recursion;
    int tok;
    char text[GMYY_TEXT_CAP];
    gm_fix number;
    int number_valid;
    char error[GMYY_ERR_CAP];
} gm_room_parser;

typedef struct gm_patch_op {
    int kind;
    int target_index;
    char target_name[GMYY_NAME_CAP];
    char s1[GMYY_NAME_CAP];
    char s2[GMYY_PATH_CAP];
    char s3[GMYY_PATH_CAP];
    long a;
    long b;
    int flag;
    gm_fix x;
    gm_fix y;
} gm_patch_op;

typedef struct gm_patch_set {
    int count;
    gm_patch_op ops[GMYY_MAX_PATCHES];
    char error[GMYY_ERR_CAP];
} gm_patch_set;

void gm_room_zero(gm_room *room);
void gm_parser_zero(gm_room_parser *p);
void gm_patch_set_zero(gm_patch_set *ps);

int gm_room_parse_memory(gm_room_parser *p, const void *data, long size, gm_room *out_room);
int gm_room_parse_fp(gm_room_parser *p, FILE *fp, gm_room *out_room);
int gm_room_load_file(gm_room_parser *p, const char *filename, gm_room *out_room);

int gm_room_find_layer_index(const gm_room *room, const char *name);
int gm_room_find_instance_index(const gm_room *room, const char *name);
const gm_room_layer *gm_room_find_layer(const gm_room *room, const char *name);
const gm_room_instance *gm_room_find_instance(const gm_room *room, const char *name);

void gm_room_dump_dsl(FILE *out, const gm_room *room);
void gm_room_dump_stats(FILE *out, const gm_room *room);
const char *gm_room_last_error(const gm_room_parser *p);
const char *gm_patch_last_error(const gm_patch_set *ps);

int gm_patch_script_parse_file(gm_patch_set *ps, const char *filename);
int gm_patch_resolve(gm_patch_set *ps, const gm_room *room);
int gm_room_patch_file(
    const char *input_room_filename,
    const char *script_filename,
    const char *output_room_filename,
    gm_room_parser *parser,
    gm_patch_set *patches,
    gm_room *scratch_room);

#endif
