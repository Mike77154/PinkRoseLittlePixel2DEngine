#include "luvscript.h"

static luv_result host_cmd(void* user, luv_str verb, int argc, const luv_value* argv, luv_value* out) {
  (void)user;
  (void)verb;
  (void)argc;
  (void)argv;
  if (out != LUV_NULL) *out = luv_val_none();
  return LUV_OK;
}

static luv_result host_input(void* user, luv_str name, luv_str type, luv_value* out) {
  (void)user;
  (void)name;
  (void)type;
  if (out != LUV_NULL) *out = luv_val_int(42);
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

static void host_log(void* user, int level, luv_str msg) {
  (void)user;
  (void)level;
  (void)msg;
}

int main(void) {
  static unsigned char parse_mem[32768UL];
  static unsigned char vm_mem[524288UL];
  const char* src;
  luv_context ctx;
  luv_program* prog;
  luv_host host;
  luv_vm vm;
  luv_vm_config cfg;
  luv_value score;
  src =
    "remember highscore = 7\n"
    "set score = 0\n"
    "when score < 10\n"
    "  add 1 to score\n"
    "end\n"
    "function heal target amount\n"
    "  add amount to target.health\n"
    "end\n"
    "do heal player 3\n";
  luv_init(&ctx, parse_mem, (luv_size)sizeof(parse_mem));
  if (luv_parse(&ctx, src, 0, &prog) != LUV_OK) return 1;
  host.user = LUV_NULL;
  host.on_command = host_cmd;
  host.on_input = host_input;
  host.persist_get = host_pget;
  host.persist_set = host_pset;
  host.log = host_log;
  cfg.var_capacity = 128;
  cfg.call_depth = 8;
  cfg.stack_capacity = 256;
  cfg.registry_capacity = 128;
  cfg.bytecode_capacity = 1024;
  cfg.function_capacity = 64;
  cfg.event_capacity = 64;
  cfg.symbol_capacity = 128;
  cfg.loop_limit = LUV_DEFAULT_LOOP_LIMIT;
  if (luv_vm_init(&vm, vm_mem, (luv_size)sizeof(vm_mem), cfg, host) != LUV_OK) return 2;
  if (luv_vm_load(&vm, prog) != LUV_OK) return 3;
  if (luv_vm_run(&vm) != LUV_OK) return 4;
  if (luv_vm_get(&vm, luv_str_lit("score"), &score) != LUV_OK) return 5;
  return score.kind == LUV_VAL_INT && score.as.i == 1 ? 0 : 6;
}
