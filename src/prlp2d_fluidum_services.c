#include "prlp2d_fluidum_services.h"
#include "prlp2d_gbar89_fusion.h"
#include "var_manager89.h"
#include "var_dsl89.h"
#include "cycler89.h"

#include <stdio.h>
#include <string.h>

#if !defined(_MSC_VER)
# if !defined(__STDC_VERSION__) || (__STDC_VERSION__ < 199901L)
int snprintf(char *str, size_t size, const char *format, ...);
# endif
#endif
#if defined(_MSC_VER)
#define PRLP2DFS_SNPRINTF _snprintf
#else
#define PRLP2DFS_SNPRINTF snprintf
#endif

#define PRLP2DFS_POSE_CAP AS89_MAX_ACTORS
#define PRLP2DFS_SCAN_CAP 32
#define PRLP2DFS_ISO_RULE_CAP 32
#define PRLP2DFS_CONF_ARENA (64U * 1024U)

typedef struct PRLP2DFS_PoseTag {
    int used;
    int actor_id;
    AS89_Position pos;
} PRLP2DFS_Pose;

typedef struct PRLP2DFS_StateTag {
    int initialized;
    int ready_count;
    char status[192];
    int service_ok[PRLP2DFS_SERVICE_COUNT];

    AS89_System actors;
    PRLP2DFS_Pose poses[PRLP2DFS_POSE_CAP];
    EQ89_System equipment;
    vr89_runtime vars;
    vm89_manager var_probe;
    iso89_context invariants;
    iso89_rule invariant_rules[PRLP2DFS_ISO_RULE_CAP];
    cea89_context condor;
    scanemu_ctx scanemu;
    scanemu_binding scan_bindings[PRLP2DFS_SCAN_CAP];
    GFA_World factions;
    cm89_manager classes;
    TS89_System things;
    GEDER_Pipeline truth;
    conf_ctx_t config;
    unsigned char config_arena[PRLP2DFS_CONF_ARENA];
} PRLP2DFS_State;

static PRLP2DFS_State prlp2dfs;

static PRLP2DFS_Pose *prlp2dfs_pose_slot(int actor_id, int create)
{
    int i;
    PRLP2DFS_Pose *free_slot;
    free_slot = 0;
    for (i = 0; i < PRLP2DFS_POSE_CAP; ++i) {
        if (prlp2dfs.poses[i].used && prlp2dfs.poses[i].actor_id == actor_id)
            return &prlp2dfs.poses[i];
        if (!prlp2dfs.poses[i].used && free_slot == 0) free_slot = &prlp2dfs.poses[i];
    }
    if (!create || free_slot == 0) return 0;
    memset(free_slot, 0, sizeof(*free_slot));
    free_slot->used = 1;
    free_slot->actor_id = actor_id;
    return free_slot;
}

static int prlp2dfs_actor_position(void *user, int actor_id, AS89_Position *out)
{
    PRLP2DFS_Pose *p;
    (void)user;
    if (out == 0) return 0;
    p = prlp2dfs_pose_slot(actor_id, 0);
    if (p == 0) return 0;
    *out = p->pos;
    return 1;
}

static int prlp2dfs_eq_resolve(void *user, int item_id, EQ89_ItemDesc *out)
{
    (void)user;
    if (out == 0 || item_id <= 0) return 0;
    memset(out, 0, sizeof(*out));
    out->item_id = item_id;
    out->model_id = item_id;
    strcpy(out->socket_name, "equipment");
    strcpy(out->attachment_name, "equipment");
    strcpy(out->model_name, "provider_pending");
    return 1;
}
static int prlp2dfs_eq_socket(void *u, int a, const char *n, int i, const void *o)
{ (void)u; (void)a; (void)n; (void)i; (void)o; return 1; }
static int prlp2dfs_eq_attach(void *u, int a, int o, const char *n, const char *s, const void *x)
{ (void)u; (void)a; (void)o; (void)n; (void)s; (void)x; return 1; }
static int prlp2dfs_eq_detach(void *u, int a, int o, const char *n)
{ (void)u; (void)a; (void)o; (void)n; return 1; }
static int prlp2dfs_eq_visible(void *u, int a, int o, const char *n, int v)
{ (void)u; (void)a; (void)o; (void)n; (void)v; return 1; }

static int prlp2dfs_cycler_count(void *ctx) { (void)ctx; return 3; }
static int prlp2dfs_cycler_read(void *ctx, int index, cycler89_item *out)
{ (void)ctx; if (out == 0 || index < 0 || index >= 3) return 0; *out = (long)(index + 1); return 1; }
static int prlp2dfs_cycler_active(void *ctx, int index, cycler89_item item)
{ (void)ctx; (void)index; (void)item; return 1; }

static void prlp2dfs_mark(int index, int ok)
{
    if (index < 0 || index >= PRLP2DFS_SERVICE_COUNT) return;
    prlp2dfs.service_ok[index] = ok ? 1 : 0;
}

void prlp2d_fluidum_services_init(void)
{
    AS89_Provider ap;
    EQ89_Provider ep;
    vm89_value vv;
    vdsl89_command cmd;
    scanemu_token token;
    scanemu_token out_token;
    Cycler89List list;
    cycler89_item next_item;
    int next_index;
    int faction_id;
    int rc;

    memset(&prlp2dfs, 0, sizeof(prlp2dfs));

    as89_init(&prlp2dfs.actors);
    memset(&ap, 0, sizeof(ap));
    ap.query_position = prlp2dfs_actor_position;
    as89_set_provider(&prlp2dfs.actors, &ap);
    prlp2dfs_mark(0, as89_count(&prlp2dfs.actors) == 0);

    memset(&ep, 0, sizeof(ep));
    ep.resolve_item = prlp2dfs_eq_resolve;
    ep.define_socket = prlp2dfs_eq_socket;
    ep.attach = prlp2dfs_eq_attach;
    ep.detach = prlp2dfs_eq_detach;
    ep.set_visible = prlp2dfs_eq_visible;
    eq89_init(&prlp2dfs.equipment, 9000, &ep);
    prlp2dfs_mark(1, prlp2dfs.equipment.initialized);

    vm89_init(&prlp2dfs.var_probe);
    vm89_value_fixed_int(&vv, 1L);
    rc = vm89_global_set(&prlp2dfs.var_probe, "fluidum_probe", &vv);
    prlp2dfs_mark(2, rc == VM89_OK && vm89_global_exists(&prlp2dfs.var_probe, "fluidum_probe"));

    memset(&cmd, 0, sizeof(cmd));
    prlp2dfs_mark(3, vdsl89_parse_line("global.fluidum_dsl = 1;", &cmd) == VDSL89_OK);

    vr89_init(&prlp2dfs.vars);
    prlp2dfs_mark(4, vr89_execute_line(&prlp2dfs.vars, 0UL,
                 "global.fluidum_ready = true;") == VR89_OK);

    iso89_context_init(&prlp2dfs.invariants, prlp2dfs.invariant_rules, PRLP2DFS_ISO_RULE_CAP);
    prlp2dfs_mark(5, iso89_add_relation(&prlp2dfs.invariants, 1UL, 1L, 2UL, 0L,
                                    ISO89_SPECOP_VICEVERSA) == ISO89_OK);
    iso89_context_clear(&prlp2dfs.invariants);

    cea89_init(&prlp2dfs.condor);
    rc = cea89_emit_values(&prlp2dfs.condor, PRLP2DFS_EVENT_BOOT, 0, 0UL, 0UL, 0, 0);
    prlp2dfs_mark(6, rc >= 0);

    scanemu89_init(&prlp2dfs.scanemu, prlp2dfs.scan_bindings, PRLP2DFS_SCAN_CAP);
    memset(&token, 0, sizeof(token));
    token.type = SCANEMU_T_KEY;
    token.code = 4;
    prlp2dfs_mark(7, scanemu89_set(&prlp2dfs.scanemu, "fluidum_probe", &token) &&
                    scanemu89_get(&prlp2dfs.scanemu, "fluidum_probe", &out_token) &&
                    out_token.code == 4);

    gfa_init(&prlp2dfs.factions);
    faction_id = gfa_register_faction(&prlp2dfs.factions, "neutral");
    prlp2dfs_mark(8, faction_id >= 0);

    cm89_manager_init(&prlp2dfs.classes, 0);
    prlp2dfs_mark(9, prlp2dfs.classes.revision != 0UL);

    ts89_init(&prlp2dfs.things, 128);
    prlp2dfs_mark(10, ts89_is_initialized(&prlp2dfs.things) && ts89_check_integrity(&prlp2dfs.things));

    GEDER_PipelineInit(&prlp2dfs.truth);
    prlp2dfs_mark(11, prlp2dfs.truth.gate_count == 0U && GEDER_FixedFromInt(1L) != 0L);

    memset(&list, 0, sizeof(list));
    list.count = prlp2dfs_cycler_count;
    list.read = prlp2dfs_cycler_read;
    list.is_active = prlp2dfs_cycler_active;
    next_item = 0L;
    next_index = -1;
    prlp2dfs_mark(12, cycler89_next(&list, 1L, 1, &next_item, &next_index) == CYCLER89_OK && next_item == 2L);

    conf_ctx_init(&prlp2dfs.config, prlp2dfs.config_arena, (unsigned int)sizeof(prlp2dfs.config_arena));
    prlp2dfs_mark(13, conf_load_ini(&prlp2dfs.config, "fluidum=1\n", 10U) == CONF_OK &&
                    conf_get_int(&prlp2dfs.config, "fluidum", 0L) == 1L);

    prlp2dfs_mark(14, prlp2d_gbar89_fusion_probe());

    prlp2dfs.ready_count = 0;
    for (rc = 0; rc < PRLP2DFS_SERVICE_COUNT; ++rc) prlp2dfs.ready_count += prlp2dfs.service_ok[rc] ? 1 : 0;
    prlp2dfs.initialized = 1;
    PRLP2DFS_SNPRINTF(prlp2dfs.status, sizeof(prlp2dfs.status),
        "fluidum %d/%d | actor=%d eq=%d vars=%d condor=%d thing=isolated gbar=v03+v04",
        prlp2dfs.ready_count, PRLP2DFS_SERVICE_COUNT,
        prlp2dfs.service_ok[0], prlp2dfs.service_ok[1],
        prlp2dfs.service_ok[2] && prlp2dfs.service_ok[3] && prlp2dfs.service_ok[4],
        prlp2dfs.service_ok[6]);
    prlp2dfs.status[sizeof(prlp2dfs.status) - 1U] = '\0';
}

void prlp2d_fluidum_services_tick(unsigned long frame)
{
    vm89_value v;
    if (!prlp2dfs.initialized) return;
    vm89_value_fixed_int(&v, (long)frame);
    (void)vr89_set(&prlp2dfs.vars, VR89_SCOPE_GLOBAL, 0UL, "engine_frame", &v);
    (void)cea89_emit_values(&prlp2dfs.condor, PRLP2DFS_EVENT_TICK, (int)(frame & 0x7fffffffUL),
                            0UL, 0UL, 0, 0);
}

void prlp2d_fluidum_services_shutdown(void)
{
    if (!prlp2dfs.initialized) return;
    (void)cea89_emit_values(&prlp2dfs.condor, PRLP2DFS_EVENT_SHUTDOWN, 0, 0UL, 0UL, 0, 0);
    ts89_shutdown(&prlp2dfs.things);
    prlp2dfs.initialized = 0;
}

int prlp2d_fluidum_services_ready(void)
{ return prlp2dfs.initialized && prlp2dfs.ready_count == PRLP2DFS_SERVICE_COUNT; }
int prlp2d_fluidum_services_ready_count(void) { return prlp2dfs.ready_count; }
const char *prlp2d_fluidum_services_status(void) { return prlp2dfs.status; }

int prlp2d_fluidum_actor_sync(int actor_id, unsigned long owner_entity_key,
                          unsigned long user_ref, int alive, int visible,
                          long x, long y, long z)
{
    PRLP2DFS_Pose *p;
    AS89_Actor *a;
    if (!prlp2dfs.initialized || actor_id <= 0) return 0;
    p = prlp2dfs_pose_slot(actor_id, 1);
    if (p == 0) return 0;
    p->pos.x = x; p->pos.y = y; p->pos.z = z;
    a = as89_find(&prlp2dfs.actors, actor_id);
    if (a == 0) {
        return as89_register(&prlp2dfs.actors, actor_id, owner_entity_key,
                             user_ref, alive, visible, 0UL);
    }
    (void)as89_set_owner_entity(&prlp2dfs.actors, actor_id, owner_entity_key);
    (void)as89_set_user_ref(&prlp2dfs.actors, actor_id, user_ref);
    (void)as89_set_alive(&prlp2dfs.actors, actor_id, alive);
    (void)as89_set_visible(&prlp2dfs.actors, actor_id, visible);
    return 1;
}

AS89_System *prlp2d_fluidum_actor_system(void) { return &prlp2dfs.actors; }
EQ89_System *prlp2d_fluidum_equipment_system(void) { return &prlp2dfs.equipment; }
vr89_runtime *prlp2d_fluidum_var_runtime(void) { return &prlp2dfs.vars; }
cea89_context *prlp2d_fluidum_condor(void) { return &prlp2dfs.condor; }
scanemu_ctx *prlp2d_fluidum_scanemu(void) { return &prlp2dfs.scanemu; }
iso89_context *prlp2d_fluidum_invariants(void) { return &prlp2dfs.invariants; }
GFA_World *prlp2d_fluidum_factions(void) { return &prlp2dfs.factions; }
cm89_manager *prlp2d_fluidum_classes(void) { return &prlp2dfs.classes; }
TS89_System *prlp2d_fluidum_things_isolated(void) { return &prlp2dfs.things; }
int prlp2d_fluidum_thing_identity_mode(void) { return PRLP2DFS_THING_IDENTITY_ISOLATED; }
GEDER_Pipeline *prlp2d_fluidum_truth_pipeline(void) { return &prlp2dfs.truth; }
conf_ctx_t *prlp2d_fluidum_config(void) { return &prlp2dfs.config; }
