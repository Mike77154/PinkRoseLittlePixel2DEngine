#ifndef GS_AST_H
#define GS_AST_H

#include "gs_cfg.h"
#include "gs_types.h"

typedef struct GsPathRef
{
    gs_u16 first_seg;
    gs_u8  seg_count;
} GsPathRef;

typedef struct GsPathSeg
{
    gs_u16 sym;
} GsPathSeg;

typedef enum GsValueKind
{
    GS_VAL_NONE = 0,
    GS_VAL_F32,
    GS_VAL_BOOL,
    GS_VAL_SYM,
    GS_VAL_TAG,
    GS_VAL_RANGE,
    GS_VAL_AXISSET,
    GS_VAL_SHAPE,
    GS_VAL_AUTO
} GsValueKind;

typedef enum GsShapeKind
{
    GS_SHAPE_NONE = 0,
    GS_SHAPE_BOX,
    GS_SHAPE_SPHERE,
    GS_SHAPE_CAPSULE
} GsShapeKind;

typedef struct GsAxisSet
{
    gs_u8  count;
    gs_u16 axis_sym[3];
    gs_f32 lo[3];
    gs_f32 hi[3];
} GsAxisSet;

typedef struct GsShapeValue
{
    gs_u8  kind;
    gs_f32 a;
    gs_f32 b;
    gs_f32 c;
} GsShapeValue;

typedef struct GsValueAst
{
    gs_u8  kind;
    gs_u8  unit_class;
    gs_u16 unit_sym;
    union
    {
        gs_f32       f32;
        gs_u8        boolean;
        gs_u16       sym;
        struct { gs_f32 lo; gs_f32 hi; } range;
        GsAxisSet    axisset;
        GsShapeValue shape;
    } u;
} GsValueAst;

typedef struct GsPropAst
{
    gs_u16 key_sym;
    gs_u16 value_idx;
    gs_u16 next;
} GsPropAst;

typedef enum GsDeclKind
{
    GS_DECL_WORLD = 0,
    GS_DECL_MATERIAL,
    GS_DECL_BODY,
    GS_DECL_ZONE
} GsDeclKind;

typedef struct GsDeclAst
{
    gs_u8  kind;
    gs_u16 name_sym;
    gs_u16 selector_value_idx;
    gs_u16 first_prop;
    gs_u16 prop_count;
    gs_u16 line;
} GsDeclAst;

typedef enum GsCmpKind
{
    GS_CMP_EQ = 0,
    GS_CMP_NE,
    GS_CMP_LT,
    GS_CMP_LE,
    GS_CMP_GT,
    GS_CMP_GE
} GsCmpKind;

typedef enum GsCondKind
{
    GS_COND_COMPARE = 0,
    GS_COND_ENTER,
    GS_COND_EXIT
} GsCondKind;

typedef struct GsCondAst
{
    gs_u8     kind;
    gs_u8     cmp;
    GsPathRef lhs;
    gs_u16    rhs_value_idx;
    gs_u16    tag_sym;
    gs_u16    next;
} GsCondAst;

typedef enum GsEffectKind
{
    GS_EFF_SET = 0,
    GS_EFF_ADD,
    GS_EFF_SUB,
    GS_EFF_MUL,
    GS_EFF_DIV,
    GS_EFF_NOISE,
    GS_EFF_CALL
} GsEffectKind;

typedef struct GsArgRef
{
    gs_u16 value_idx;
} GsArgRef;

typedef struct GsEffectAst
{
    gs_u8     kind;
    GsPathRef target;
    gs_u16    value_idx;
    gs_u16    call_sym;
    gs_u16    first_arg;
    gs_u8     arg_count;
    gs_u16    next;
} GsEffectAst;

typedef struct GsRuleAst
{
    gs_u16 name_sym;
    gs_u16 first_cond;
    gs_u16 cond_count;
    gs_u16 first_eff;
    gs_u16 eff_count;
    gs_u16 line;
} GsRuleAst;

typedef struct GsAst
{
    GsPathSeg   path_segs[GS_MAX_PATH_SEGS];
    gs_u16      path_seg_count;

    GsValueAst  values[GS_MAX_VALUES];
    gs_u16      value_count;

    GsPropAst   props[GS_MAX_PROPS];
    gs_u16      prop_count;

    GsDeclAst   decls[GS_MAX_DECLS];
    gs_u16      decl_count;

    GsCondAst   conds[GS_MAX_CONDS];
    gs_u16      cond_count;

    GsEffectAst effects[GS_MAX_EFFECTS];
    gs_u16      effect_count;

    GsArgRef    args[GS_MAX_ARGS];
    gs_u16      arg_count;

    GsRuleAst   rules[GS_MAX_RULES];
    gs_u16      rule_count;
} GsAst;

void gs_ast_init(GsAst *ast);

#endif
