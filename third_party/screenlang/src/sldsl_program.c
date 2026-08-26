#include "sldsl_internal.h"

void sldsl_program_init(SlDslProgram *program)
{
    if (program == 0) return;
    sldsl_zero(program, (int)sizeof(*program));
}

int sldsl_program_emit(SlDslProgram *program, int opcode, int a, int b, int c)
{
    int idx;
    if (program == 0) return SLDSL_ERR;
    if (program->code_count >= SLDSL_MAX_INSTRUCTIONS) return SLDSL_ERR_CAPACITY;
    idx = program->code_count;
    ++program->code_count;
    program->code[idx].opcode = opcode;
    program->code[idx].a = a;
    program->code[idx].b = b;
    program->code[idx].c = c;
    return idx;
}

void sldsl_dump_program(const SlDslProgram *program, SlDslEmitFn emit, void *user)
{
    int i;
    const SlDslInstruction *ins;
    if (program == 0) return;
    for (i = 0; i < program->code_count; ++i) {
        ins = &program->code[i];
        sldsl_emit_int_pad3(emit, user, i);
        sldsl_emit(emit, user, " ");
        sldsl_emit(emit, user, sldsl_opcode_name(ins->opcode));
        sldsl_emit(emit, user, " a=");
        sldsl_emit_int(emit, user, ins->a);
        sldsl_emit(emit, user, " b=");
        sldsl_emit_int(emit, user, ins->b);
        sldsl_emit(emit, user, " c=");
        sldsl_emit_int(emit, user, ins->c);
        sldsl_emit_lf(emit, user);
    }
}

static void put_u32(unsigned char *p, unsigned int v)
{
    p[0] = (unsigned char)(v & 255u);
    p[1] = (unsigned char)((v >> 8) & 255u);
    p[2] = (unsigned char)((v >> 16) & 255u);
    p[3] = (unsigned char)((v >> 24) & 255u);
}

static unsigned int get_u32(const unsigned char *p)
{
    unsigned int v;
    v = (unsigned int)p[0];
    v |= ((unsigned int)p[1]) << 8;
    v |= ((unsigned int)p[2]) << 16;
    v |= ((unsigned int)p[3]) << 24;
    return v;
}

int sldsl_program_serialize_binary(const SlDslProgram *program, unsigned char *buffer, int capacity, int *out_size)
{
    int need;
    int pos;
    int i;
    const SlDslInstruction *ins;
    if (out_size != 0) *out_size = 0;
    if (program == 0 || buffer == 0 || capacity < 0) return SLDSL_ERR;
    need = 16 + program->code_count * 16;
    if (out_size != 0) *out_size = need;
    if (capacity < need) return SLDSL_ERR_CAPACITY;
    buffer[0] = 'S';
    buffer[1] = 'L';
    buffer[2] = 'D';
    buffer[3] = '3';
    put_u32(buffer + 4, (unsigned int)SLDSL_VERSION_MAJOR);
    put_u32(buffer + 8, (unsigned int)SLDSL_VERSION_MINOR);
    put_u32(buffer + 12, (unsigned int)program->code_count);
    pos = 16;
    for (i = 0; i < program->code_count; ++i) {
        ins = &program->code[i];
        put_u32(buffer + pos, (unsigned int)ins->opcode);
        put_u32(buffer + pos + 4, (unsigned int)ins->a);
        put_u32(buffer + pos + 8, (unsigned int)ins->b);
        put_u32(buffer + pos + 12, (unsigned int)ins->c);
        pos += 16;
    }
    return SLDSL_OK;
}

int sldsl_program_deserialize_binary(const unsigned char *buffer, int size, SlDslProgram *program)
{
    int count;
    int pos;
    int i;
    if (buffer == 0 || program == 0 || size < 16) return SLDSL_ERR;
    if (!(buffer[0] == 'S' && buffer[1] == 'L' && buffer[2] == 'D' && buffer[3] == '3')) return SLDSL_ERR_PARSE;
    count = (int)get_u32(buffer + 12);
    if (count < 0 || count > SLDSL_MAX_INSTRUCTIONS) return SLDSL_ERR_CAPACITY;
    if (size < 16 + count * 16) return SLDSL_ERR_PARSE;
    sldsl_program_init(program);
    pos = 16;
    for (i = 0; i < count; ++i) {
        program->code[i].opcode = (int)get_u32(buffer + pos);
        program->code[i].a = (int)get_u32(buffer + pos + 4);
        program->code[i].b = (int)get_u32(buffer + pos + 8);
        program->code[i].c = (int)get_u32(buffer + pos + 12);
        pos += 16;
    }
    program->code_count = count;
    return SLDSL_OK;
}
