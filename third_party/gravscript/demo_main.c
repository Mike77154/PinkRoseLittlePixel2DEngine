#include <stdio.h>
#include <string.h>
#include "gs_ast.h"
#include "gs_bind.h"
#include "gs_build.h"
#include "gs_diag.h"
#include "gs_lexer.h"
#include "gs_parser.h"
#include "gs_runtime.h"
#include "gs_symtab.h"
#include "gs_transpile.h"

static int read_file_into(const char *path, char *buf, unsigned long cap, unsigned long *used)
{
    FILE *fp;
    size_t n;

    fp = fopen(path, "rb");
    if (!fp)
        return 0;

    n = fread(buf, 1u, (size_t)(cap - 1ul), fp);
    fclose(fp);
    buf[n] = '\0';
    *used = (unsigned long)n;
    return 1;
}

int main(int argc, char **argv)
{
    GsSymtab symtab;
    GsBinder binder;
    GsLexer lexer;
    GsToken tokens[GS_MAX_TOKENS];
    gs_u16 token_count;
    GsParser parser;
    GsAst ast;
    GsIrInstr ir[GS_MAX_IR];
    gs_u16 ir_count;
    GsModule mod;
    GsRuntime rt;
    GsBodyState hero_state;
    GsDiag diag;
    char src[65536];
    unsigned long src_len;
    char canon[16384];
    gs_u32 canon_used;
    gs_u16 moon_sym;
    gs_u16 mud_sym;
    GsEvent ev;
    static const char *demo_parts[] =
    {
        "world:\n"
        "    gravity: 9.81 m/s2\n"
        "    air_drag: 0.02\n"
        "    sleep_after: 1.0 s\n\n",

        "material wood:\n"
        "    density: 0.70\n"
        "    friction: 0.55\n"
        "    bounciness: 0.18\n"
        "    drag: 0.01\n\n",

        "body hero:\n"
        "    material: wood\n"
        "    mass: 78 kg\n"
        "    lock_rot: yes\n"
        "    shape: capsule(0.45, 1.80)\n\n",

        "zone lake @ x:20..60, y:-4..2:\n"
        "    gravity: 2.50 m/s2\n"
        "    drag: 0.35\n"
        "    buoyancy: 0.90\n"
        "    splash: yes\n\n",

        "rule moon_mode:\n"
        "    when moon == on\n"
        "    -> world.gravity = 1.62 m/s2\n"
        "    -> jump_force x1.80\n"
        "    -> call radial_impulse(20, 5)\n\n",

        "rule mud_patch:\n"
        "    when body enters #mud\n"
        "    -> friction +0.30\n"
        "    -> speed x0.70\n",

        0
    };

    gs_symtab_init(&symtab);
    if (!gs_register_builtins(&binder, &symtab))
    {
        printf("builtin registration failed\n");
        return 1;
    }

    if (argc > 1)
    {
        if (!read_file_into(argv[1], src, sizeof(src), &src_len))
        {
            printf("cannot read file: %s\n", argv[1]);
            return 1;
        }
    }
    else
    {
        gs_u16 pi;
        src[0] = '\0';
        src_len = 0ul;
        for (pi = 0; demo_parts[pi] != 0; ++pi)
        {
            size_t part_len;
            part_len = strlen(demo_parts[pi]);
            if (src_len + (unsigned long)part_len + 1ul >= sizeof(src))
            {
                printf("demo source too large\n");
                return 1;
            }
            memcpy(src + src_len, demo_parts[pi], part_len);
            src_len += (unsigned long)part_len;
        }
        src[src_len] = '\0';
    }

    gs_diag_clear(&diag);

    gs_lexer_init(&lexer, src, (gs_u32)src_len, &symtab);
    if (!gs_lex_all(&lexer, tokens, GS_MAX_TOKENS, &token_count, &diag))
    {
        printf("lexer error at %u:%u: %s\n", (unsigned)diag.line, (unsigned)diag.col, diag.msg);
        return 1;
    }

    gs_parser_init(&parser, tokens, token_count, &ast, &diag);
    if (!gs_parse_module(&parser))
    {
        printf("parser error at %u:%u: %s\n", (unsigned)diag.line, (unsigned)diag.col, diag.msg);
        return 1;
    }

    if (!gs_build_module(&ast, &symtab, &binder, &mod, ir, &ir_count, &diag))
    {
        printf("build error at %u:%u: %s\n", (unsigned)diag.line, (unsigned)diag.col, diag.msg);
        return 1;
    }

    if (!gs_emit_bc(ir, ir_count, &mod, &diag))
    {
        printf("emit error at %u:%u: %s\n", (unsigned)diag.line, (unsigned)diag.col, diag.msg);
        return 1;
    }

    if (!gs_transpile_canonical(&ast, &symtab, canon, sizeof(canon), &canon_used, &diag))
    {
        printf("transpile error at %u:%u: %s\n", (unsigned)diag.line, (unsigned)diag.col, diag.msg);
        return 1;
    }

    printf("=== canonical ===\n%s\n", canon);
    printf("materials=%u bodies=%u zones=%u rules=%u bc=%u\n",
           (unsigned)mod.material_count,
           (unsigned)mod.body_count,
           (unsigned)mod.zone_count,
           (unsigned)mod.rule_count,
           (unsigned)mod.bc_count);

    gs_runtime_init(&rt, &mod, &binder);

    hero_state.speed = 10.0f;
    hero_state.jump_force = 5.0f;
    hero_state.friction = 0.50f;
    hero_state.grounded = 1;

    moon_sym = gs_sym_intern(&symtab, "moon", 4, GS_SYM_USER);
    ev.type = GS_EVT_SIGNAL_BOOL;
    ev.signal_sym = moon_sym;
    ev.value.kind = GS_DYN_BOOL;
    ev.value.u.boolean = 1;
    ev.body_ptr = &hero_state;
    ev.zone_ptr = 0;
    ev.tag_sym = GS_INVALID_U16;
    if (!gs_runtime_dispatch(&rt, &ev))
    {
        printf("runtime dispatch failed for moon event\n");
        return 1;
    }

    mud_sym = gs_sym_intern(&symtab, "mud", 3, GS_SYM_TAG);
    ev.type = GS_EVT_ENTER_TAG;
    ev.tag_sym = mud_sym;
    ev.body_ptr = &hero_state;
    if (!gs_runtime_dispatch(&rt, &ev))
    {
        printf("runtime dispatch failed for mud event\n");
        return 1;
    }

    printf("world.gravity=%.3f\n", (double)rt.world.gravity);
    printf("hero.jump_force=%.3f hero.speed=%.3f hero.friction=%.3f\n",
           (double)hero_state.jump_force,
           (double)hero_state.speed,
           (double)hero_state.friction);

    return 0;
}
