/* demo_main.c - minimal driver showing registry + reflection + invoke */

#include <stdio.h>
#include "api_telecom.h"

/* from demo_audio.c */
typedef struct AudioSys {
    int sf2_loaded;
    int midi_loaded;
} AudioSys;

int demo_audio_bind_register(api_tc_ctx *tc, AudioSys *audio);

static void pre(api_tc_ctx *ctx, const api_tc_entry *e, const api_tc_value *args, int argc, void *hu) {
    (void)ctx; (void)args; (void)argc; (void)hu;
    printf("[telecom] -> %s\n", e->name);
}

static void post(api_tc_ctx *ctx, const api_tc_entry *e, const api_tc_value *args, int argc, int rc, const api_tc_value *ret, void *hu) {
    (void)ctx; (void)args; (void)argc; (void)ret; (void)hu;
    printf("[telecom] <- %s (rc=%d:%s)\n", e->name, rc, api_tc_errstr(rc));
}

static void dump_registry(api_tc_ctx *tc) {
    int i, j;
    int n;
    const api_tc_entry *e;

    n = api_tc_count(tc);
    printf("\n[reflection] %d commands\n", n);

    for (i = 0; i < n; i++) {
        e = api_tc_at(tc, i);
        if (!e) continue;

        printf(" - %s(", e->name);
        for (j = 0; j < e->param_count; j++) {
            const char *pn;
            pn = (e->params && e->params[j].name) ? e->params[j].name : "?";
            printf("%s%s", (j ? ", " : ""), pn);
        }
        printf(")\n");
    }
}

int main(void) {
    api_tc_ctx tc;
    api_tc_entry storage[64];
    AudioSys audio;
    int rc;

    api_tc_value a0[1];
    api_tc_value r; /* unused here */

    audio.sf2_loaded = 0;
    audio.midi_loaded = 0;

    rc = api_tc_init(&tc, storage, 64);
    if (rc != API_TC_OK) {
        printf("init failed: %s\n", api_tc_errstr(rc));
        return 1;
    }

    api_tc_set_hooks(&tc, pre, post, (void*)0);

    rc = demo_audio_bind_register(&tc, &audio);
    if (rc != API_TC_OK) {
        printf("bind failed: %s\n", api_tc_errstr(rc));
        return 1;
    }

    dump_registry(&tc);

    /* Simulate DSL lines:
         load_sf2("assets/fluidg3.sf2")
         load_midi("assets/music/test.mid")
    */
    a0[0] = api_tc_v_str("assets/fluidg3.sf2");
    rc = api_tc_invoke(&tc, "load_sf2", a0, 1, (api_tc_value*)0);
    if (rc != API_TC_OK) printf("invoke error: %s\n", api_tc_errstr(rc));

    a0[0] = api_tc_v_str("assets/music/test.mid");
    rc = api_tc_invoke(&tc, "load_midi", a0, 1, (api_tc_value*)0);
    if (rc != API_TC_OK) printf("invoke error: %s\n", api_tc_errstr(rc));

    /* Example of calling a non-void would require an out_ret:
       rc = api_tc_invoke(&tc, "some_i32_fn", args, argc, &r);
    */
    (void)r;

    return 0;
}
