#include "luvscript.h"
#include <stdio.h>

#define LUV_CLI_SRC_CAP (256UL * 1024UL)
#define LUV_CLI_PARSE_CAP (512UL * 1024UL)
#define LUV_CLI_VM_CAP (512UL * 1024UL)

static char g_src[LUV_CLI_SRC_CAP];
static unsigned char g_parse_mem[LUV_CLI_PARSE_CAP];
static unsigned char g_vm_mem[LUV_CLI_VM_CAP];

static int streq_c(const char* a, const char* b) {
  luv_size i;
  if (a == LUV_NULL || b == LUV_NULL) return 0;
  i = 0;
  while (a[i] != '\0' && b[i] != '\0') {
    if (a[i] != b[i]) return 0;
    i++;
  }
  return a[i] == b[i];
}

static luv_size read_file(const char* path, char* out, luv_size cap) {
  FILE* f;
  luv_size n;
  f = fopen(path, "rb");
  if (f == LUV_NULL) return 0;
  n = fread(out, 1, cap - 1, f);
  out[n] = '\0';
  (void)fclose(f);
  return n;
}

static void print_str(luv_str s) {
  printf("%.*s", (int)s.len, s.ptr == LUV_NULL ? "" : s.ptr);
}

static void print_value(luv_value v) {
  long whole;
  long frac;
  long raw;
  switch (v.kind) {
    case LUV_VAL_INT:
      printf("%ld", (long)v.as.i);
      break;
    case LUV_VAL_FIXED:
      raw = (long)v.as.fx;
      if (raw < 0) { putchar('-'); raw = -raw; }
      whole = raw >> LUV_FIXED_SHIFT;
      frac = ((raw & (LUV_FIXED_ONE - 1)) * 1000L) / LUV_FIXED_ONE;
      printf("%ld.%03ld", whole, frac);
      break;
    case LUV_VAL_BOOL:
      printf("%s", v.as.b ? "true" : "false");
      break;
    case LUV_VAL_STR:
      print_str(v.as.s);
      break;
    default:
      printf("none");
      break;
  }
}

static void host_log(void* user, int level, luv_str msg) {
  (void)user;
  fprintf(stderr, "[luv:%d] %.*s\n", level, (int)msg.len, msg.ptr == LUV_NULL ? "" : msg.ptr);
}

static luv_result host_cmd(void* user, luv_str verb, int argc, const luv_value* argv, luv_value* out) {
  int i;
  (void)user;
  printf("command ");
  print_str(verb);
  for (i = 0; i < argc; i++) {
    printf(" ");
    print_value(argv[i]);
  }
  printf("\n");
  if (out != LUV_NULL) *out = luv_val_none();
  return LUV_OK;
}

static luv_result host_input(void* user, luv_str name, luv_str type, luv_value* out) {
  (void)user;
  (void)name;
  (void)type;
  if (out != LUV_NULL) *out = luv_val_int(0);
  return LUV_OK;
}

static luv_result host_pget(void* user, luv_str key, luv_value* out) {
  (void)user;
  (void)key;
  if (out != LUV_NULL) *out = luv_val_none();
  return LUV_ERR_NOT_FOUND;
}

static luv_result host_pset(void* user, luv_str key, luv_value val) {
  (void)user;
  (void)key;
  (void)val;
  return LUV_OK;
}

static luv_result stdout_writer(void* user, const char* bytes, luv_size len) {
  (void)user;
  if (fwrite(bytes, 1, len, stdout) != len) return LUV_ERR_RUNTIME;
  return LUV_OK;
}

static void dump_tokens(const char* src, luv_size len) {
  luv_diag diag;
  luv_lexer lx;
  luv_token t;
  diag.code = LUV_OK;
  diag.detail = luv_str_lit("");
  luv_lexer_init(&lx, src, len, &diag);
  do {
    t = luv_lexer_next(&lx);
    printf("%u:%u %-12s ", (unsigned)t.span.line, (unsigned)t.span.col, luv_token_name(t.kind));
    if (t.lexeme.ptr != LUV_NULL && t.lexeme.len > 0) print_str(t.lexeme);
    printf("\n");
  } while (t.kind != LUV_TOK_EOF && diag.code == LUV_OK);
}


static luv_result compile_for_check(luv_program* prog, luv_diag* out_diag) {
  luv_arena arena;
  luv_compiler comp;
  luv_compile_config ccfg;
  luv_result r;
  if (out_diag != LUV_NULL) luv_error_clear(out_diag);
  luv_arena_init(&arena, g_vm_mem, (luv_size)sizeof(g_vm_mem));
  ccfg.bytecode_capacity = 1024;
  ccfg.function_capacity = 64;
  ccfg.event_capacity = 64;
  ccfg.symbol_capacity = 128;
  luv_compiler_init(&comp, &arena, ccfg);
  r = luv_compile_program(&comp, prog);
  if (out_diag != LUV_NULL) *out_diag = comp.diag;
  return r;
}

static void dump_bytecode(luv_bytecode* bc) {
  int i;
  for (i = 0; i < bc->count; i++) {
    printf("%04d %-14s a=%d ", i, luv_bc_op_name(bc->code[i].op), bc->code[i].a);
    if (bc->code[i].name.ptr != LUV_NULL) {
      printf("name=");
      print_str(bc->code[i].name);
      printf(" ");
    }
    if (bc->code[i].value.kind != LUV_VAL_NONE) {
      printf("value=");
      print_value(bc->code[i].value);
    }
    printf("\n");
  }
}

static void usage(void) {
  printf("luv_cli [--check|--run|--tokens|--bytecode|--c89] file.luv\n");
}

int main(int argc, char** argv) {
  const char* mode;
  const char* path;
  luv_size n;
  luv_context ctx;
  luv_program* prog;
  luv_result r;
  luv_host host;
  luv_vm_config cfg;
  luv_vm vm;
  luv_writer w;
  if (argc < 2) {
    usage();
    return 2;
  }
  mode = "--run";
  path = argv[1];
  if (argc >= 3) {
    mode = argv[1];
    path = argv[2];
  }
  n = read_file(path, g_src, LUV_CLI_SRC_CAP);
  if (n == 0) {
    fprintf(stderr, "could not read file\n");
    return 3;
  }
  if (streq_c(mode, "--tokens")) {
    dump_tokens(g_src, n);
    return 0;
  }
  luv_init(&ctx, g_parse_mem, (luv_size)sizeof(g_parse_mem));
  r = luv_parse(&ctx, g_src, n, &prog);
  if (r != LUV_OK) {
    fprintf(stderr, "parse error %d at %u:%u: %.*s\n", (int)r, (unsigned)ctx.diag.span.line, (unsigned)ctx.diag.span.col, (int)ctx.diag.detail.len, ctx.diag.detail.ptr == LUV_NULL ? "" : ctx.diag.detail.ptr);
    return 4;
  }
  if (streq_c(mode, "--check")) {
    luv_diag check_diag;
    r = compile_for_check(prog, &check_diag);
    if (r != LUV_OK) {
      fprintf(stderr, "check error %s at %u:%u: %.*s\n", luv_error_name(r), (unsigned)check_diag.span.line, (unsigned)check_diag.span.col, (int)check_diag.detail.len, check_diag.detail.ptr == LUV_NULL ? "" : check_diag.detail.ptr);
      return 5;
    }
    printf("ok\n");
    return 0;
  }
  if (streq_c(mode, "--c89")) {
    w.user = LUV_NULL;
    w.write = stdout_writer;
    r = luv_transpile_c89(prog, w);
    return r == LUV_OK ? 0 : 5;
  }
  host.user = LUV_NULL;
  host.log = host_log;
  host.on_command = host_cmd;
  host.on_input = host_input;
  host.persist_get = host_pget;
  host.persist_set = host_pset;
  cfg.var_capacity = 128;
  cfg.call_depth = 16;
  cfg.stack_capacity = 256;
  cfg.registry_capacity = 128;
  cfg.bytecode_capacity = 1024;
  cfg.function_capacity = 64;
  cfg.event_capacity = 64;
  cfg.symbol_capacity = 128;
  cfg.loop_limit = LUV_DEFAULT_LOOP_LIMIT;
  r = luv_vm_init(&vm, g_vm_mem, (luv_size)sizeof(g_vm_mem), cfg, host);
  if (r != LUV_OK) return 6;
  r = luv_vm_load(&vm, prog);
  if (r != LUV_OK) return 7;
  if (streq_c(mode, "--bytecode")) {
    dump_bytecode(&prog->main_bc);
    return 0;
  }
  r = luv_vm_run(&vm);
  return r == LUV_OK ? 0 : 8;
}
