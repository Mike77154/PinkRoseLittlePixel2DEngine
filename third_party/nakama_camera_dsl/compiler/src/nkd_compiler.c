#include "nakama_camera_dsl/nkd_compiler.h"
#include "nakama_camera_dsl/nkd_lexer.h"
#include "nakama_camera_dsl/nkd_parser.h"
#include "nakama_camera_dsl/nkd_semantics.h"
#include "nakama_camera_dsl/nkd_ir.h"
#include "nakama_camera_dsl/nkd_bytecode.h"
#include "nakama_camera_dsl/nkd_program.h"

void nkd_compiler_init(nkd_compiler *c)
{
    if (c == 0) {
        return;
    }
    nkd_program_init(&c->program);
    c->stage = NKD_COMPILER_STAGE_EMPTY;
}

int nkd_compiler_compile_program(nkd_program *p, const char *source)
{
    if (p == 0 || source == 0) {
        return 0;
    }

    nkd_program_init(p);
    if (!nkd_lex(p, source)) {
        return 0;
    }
    if (!nkd_parse(p)) {
        return 0;
    }
    if (!nkd_semantics_check(p)) {
        return 0;
    }
    if (!nkd_build_ir(p)) {
        return 0;
    }
    if (!nkd_compile(p)) {
        return 0;
    }
    return 1;
}

int nkd_compiler_compile(nkd_compiler *c, const char *source)
{
    if (c == 0 || source == 0) {
        return 0;
    }

    nkd_program_init(&c->program);
    c->stage = NKD_COMPILER_STAGE_EMPTY;

    if (!nkd_lex(&c->program, source)) {
        return 0;
    }
    c->stage = NKD_COMPILER_STAGE_LEXED;

    if (!nkd_parse(&c->program)) {
        return 0;
    }
    c->stage = NKD_COMPILER_STAGE_PARSED;

    if (!nkd_semantics_check(&c->program)) {
        return 0;
    }
    c->stage = NKD_COMPILER_STAGE_SEMANTICS;

    if (!nkd_build_ir(&c->program)) {
        return 0;
    }
    c->stage = NKD_COMPILER_STAGE_IR;

    if (!nkd_compile(&c->program)) {
        return 0;
    }
    c->stage = NKD_COMPILER_STAGE_BYTECODE;

    return 1;
}

nkd_program *nkd_compiler_program(nkd_compiler *c)
{
    if (c == 0) {
        return 0;
    }
    return &c->program;
}

const nkd_program *nkd_compiler_program_const(const nkd_compiler *c)
{
    if (c == 0) {
        return 0;
    }
    return &c->program;
}

const char *nkd_compiler_error(const nkd_compiler *c)
{
    if (c == 0) {
        return "compiler is null";
    }
    return nkd_program_error(&c->program);
}

int nkd_compiler_stage(const nkd_compiler *c)
{
    if (c == 0) {
        return NKD_COMPILER_STAGE_EMPTY;
    }
    return c->stage;
}
