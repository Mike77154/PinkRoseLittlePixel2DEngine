/* examples/main.c */
#include <stdio.h>
#include <string.h>
#include "gfo_runtime.h"
#include "gfo_transpile.h"

/* Very small demo binding layer */

typedef struct {
  const gfo_symtab* sym;
} demo_engine;

static gfo_u16 demo_resolve(void* u, gfo_u16 sym_id){
  /* In a real engine: map sym_id -> function pointer index. Here, use sym_id directly. */
  (void)u;
  return sym_id;
}

static void demo_call_invoker(void* u, gfo_u16 inv_id, gfo_self self, const gfo_value* argv, gfo_u8 argc){
  demo_engine* e = (demo_engine*)u;
  gfo_str name = gfo_sym_name_by_id(e->sym, inv_id);
  printf("[INV] self=%lu  %.*s(", (unsigned long)self, (int)name.len, name.ptr);
  {
    gfo_u8 i;
    for(i=0;i<argc;i++){
      if(i) printf(", ");
      if(argv[i].t == GFO_VAL_I32) printf("%ld", (long)argv[i].v.i);
      else if(argv[i].t == GFO_VAL_BOOL) printf("%s", argv[i].v.b ? "true" : "false");
      else if(argv[i].t == GFO_VAL_STR) printf("\"%.*s\"", (int)argv[i].v.s.len, argv[i].v.s.ptr);
      else if(argv[i].t == GFO_VAL_PATH) printf("path(%.*s)", (int)argv[i].v.s.len, argv[i].v.s.ptr);
      else if(argv[i].t == GFO_VAL_UNKNOWN) printf("?");
      else if(argv[i].t == GFO_VAL_SYM){
        gfo_str s = gfo_sym_name_by_id(e->sym, argv[i].v.sym);
        if(s.ptr) printf("sym(%.*s)", (int)s.len, s.ptr);
        else printf("sym(#%u)", (unsigned)argv[i].v.sym);
      } else {
        printf("<?>");
      }
    }
  }
  printf(")\n");
}

static void demo_call_handler(void* u, gfo_u16 hnd_id, gfo_self self){
  demo_engine* e = (demo_engine*)u;
  gfo_str name = gfo_sym_name_by_id(e->sym, hnd_id);
  printf("[HND] self=%lu  @%.*s\n", (unsigned long)self, (int)name.len, name.ptr);
}

static void demo_call_script(void* u, gfo_u16 lang_id, gfo_self self, gfo_str code){
  demo_engine* e = (demo_engine*)u;
  gfo_str lang = gfo_sym_name_by_id(e->sym, lang_id);
  printf("[SCRIPT] self=%lu lang=%.*s\n%.*s\n", (unsigned long)self, (int)lang.len, lang.ptr, (int)code.len, code.ptr);
}

int main(void){
  /* memory block (no malloc inside gfo) */
  static unsigned char mem[4*1024*1024]; /* 4 MiB arena for demo */
  gfo_ctx ctx;
  gfo_limits lim;
  gfo_binds binds;
  demo_engine eng;

  const char* dsl =
    "[player]\n"
    "life = 100\n"
    "\n"
    "*create\n"
    "init_player()\n"
    "@special_physics\n"
    "\n"
    "*step\n"
    "player_controller(1, true, \"hi\", run)\n"
    "script: python\n"
    "print(\"tick\", self)\n"
    ":\n"
    "\n"
    "*render\n"
    "draw_player()\n"
    "\n"
    "*destroy\n"
    "particle_emit()\n";

  lim.max_types = 64;
  lim.max_instances = 64;
  lim.max_props = 256;

/* Optional: compute arena requirement for this config (exact, includes alignment). */
{
  gfo_caps caps = gfo_caps_default(lim);
  gfo_u32 need = gfo_estimate_arena_bytes(lim, caps);
  printf("[gfo] arena need ~= %lu bytes\n", (unsigned long)need);
  if((gfo_u32)sizeof(mem) < need){
    printf("[gfo] ERROR: demo mem is too small (have %lu)\n", (unsigned long)sizeof(mem));
    return 1;
  }
}

  eng.sym = &ctx.sym;

  binds.user = &eng;
  binds.resolve_invoker = demo_resolve;
  binds.resolve_handler = demo_resolve;
  binds.resolve_lang = demo_resolve;
  binds.call_invoker = demo_call_invoker;
  binds.call_handler = demo_call_handler;
  binds.call_script_block = demo_call_script;

  if(gfo_init(&ctx, mem, sizeof(mem), lim, binds) != GFO_OK){
    printf("init failed\n");
    return 1;
  }
  if(gfo_compile(&ctx, dsl, (gfo_u32)strlen(dsl)) != GFO_OK){
    printf("compile failed\n");
    return 1;
  }

  {
    gfo_u16 inst;
    gfo_str tn; tn.ptr="player"; tn.len=6;
    if(gfo_spawn(&ctx, tn, 123, &inst) != GFO_OK){
      printf("spawn failed\n");
      return 1;
    }

    gfo_tick_all(&ctx, GFO_LC_STEP);
    gfo_tick_all(&ctx, GFO_LC_RENDER);
    gfo_kill(&ctx, inst);
  }

  /* transpile to header (demo) */
  {
    static char outbuf[64*1024];
    gfo_out o;
    gfo_out_init(&o, outbuf, sizeof(outbuf));
    gfo_transpile_c_header(&ctx, &o, "GFO_EMBEDDED_H");
    printf("\n--- transpiled header (first 400 chars) ---\n%.*s\n", 400, outbuf);
  }

  return 0;
}
