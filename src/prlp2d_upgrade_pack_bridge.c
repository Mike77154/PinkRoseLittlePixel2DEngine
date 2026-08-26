/*
   prlp2d_upgrade_pack_bridge.c
   Non-invasive bridge for the PinkRoseLittlePixel2DEngine upgrade pack.

   Vendor rule: all library code stays unmodified under third_party/.
   This file owns only engine-side glue, boot probes, tiny runtime contexts and
   draw/input adapters.
*/

#include "prlp2d_upgrade_pack_bridge.h"
#include "prlp2d_fluidum_services.h"

#include <stdio.h>
#include <string.h>

#if !defined(_MSC_VER)
#  if !defined(__STDC_VERSION__) || (__STDC_VERSION__ < 199901L)
int snprintf(char *str, size_t size, const char *format, ...);
#  endif
#endif

#if defined(_MSC_VER)
#define PRLP2DUP_SNPRINTF _snprintf
#else
#define PRLP2DUP_SNPRINTF snprintf
#endif

#include "gscreen89.h"
#include "screenlang_dsl.h"
#include "gmenu89.h"
#include "lumi_api.h"
#include "luvscript.h"
#include "gkinv.h"
#include "pbb_item_system.h"
#include "pbb_item_iter.h"
#include "pbb_item_events.h"
#include "2D_projectboltbullet_core.h"
#include "gv2d/gv2d.h"
#include "gatecore.h"
#include "bvh.h"
#include "gbar89.h"

#define PRLP2DUP_LIB_COUNT 13
#define PRLP2DUP_INV_SLOT_COUNT 32
#define PRLP2DUP_INV_DEF_COUNT 4
#define PRLP2DUP_LUV_PARSE_MEM (64UL * 1024UL)
#define PRLP2DUP_LUV_VM_MEM (512UL * 1024UL)
#define PRLP2DUP_STATUS_MAX 160
#define PRLP2DUP_BVH_SOURCE_MAX 2048

#define PRLP2DUP_PROJ_SPARK 1
#define PRLP2DUP_OWNER_SYSTEM 7001

typedef struct PRLP2DUP_StateTag {
    int initialized;
    int ready;
    int ready_count;
    char status[PRLP2DUP_STATUS_MAX];
    PRLP2DUP_Host host;

    int ok_gscreen;
    int ok_screenlang;
    int ok_gmenu;
    int ok_lumi;
    int ok_luv;
    int ok_gkinv;
    int ok_items;
    int ok_pbb2d;
    int ok_gv2d;
    int ok_gatecore;
    int ok_bvh;
    int ok_gbar;
    int ok_fluidum;

    GS89_Context screen;
    int screen_id;
    int status_label_id;
    int bar_id;

    SlDslRegistry sl_registry;
    SlDslAst sl_ast;
    SlDslProgram sl_program;
    SlDslDiagList sl_diags;
    SlDslParseOptions sl_options;

    GMENU_Context menu;
    int menu_id;
    int menu_toggle;
    int menu_quality;
    int pause_open;
    int in_up_press;
    int in_down_press;
    int in_left_press;
    int in_right_press;
    int in_accept_press;
    int in_cancel_press;
    int game_projectile_spawned;
    int game_projectile_last_id;
    int vision_debug_enabled;

    int player_x;
    int player_y;
    int player_w;
    int player_h;
    int player_dir;
    int zombie_x;
    int zombie_y;
    int zombie_w;
    int zombie_h;
    int zombie_dir;
    int zombie_id;
    int pickup_interact_count;
    int pickup_touch_count;
    int pickup_last_item_id;
    int pickup_last_added_item_id;
    int pickup_last_added_qty;

    lumi_api_workspace lumi_ws;

    unsigned char luv_parse_mem[PRLP2DUP_LUV_PARSE_MEM];
    unsigned char luv_vm_mem[PRLP2DUP_LUV_VM_MEM];
    luv_context luv_ctx;
    luv_vm luv_vm_runtime;

    gkinv_ItemDef inv_defs[PRLP2DUP_INV_DEF_COUNT];
    gkinv_ItemDB inv_db;
    gkinv_Slot inv_slots[PRLP2DUP_INV_SLOT_COUNT];
    gkinv_Container inv;

    PBB_ItemWorld item_world;
    int item_actor_id;
    int item_def_medkit;
    int item_spawn_id;

    PBB2D_Context projectile_core;
    PBB2D_Hooks projectile_hooks;

    gv2d_sensor vision_sensor;
    gv2d_target vision_targets[3];
    gv2d_hit vision_hits[4];
    gv2d_query vision_query;
    gv2d_memory_config vision_mem_cfg;
    gv2d_memory vision_memory;
    gv2d_debug_prim vision_debug_items[16];
    gv2d_debug_stream vision_debug;

    GK_Context gate_ctx;
    GK_GateResult gate_result;
    BVH_Context bvh_ctx;
    int bvh_node_count;
    int bvh_bar_count;
    char bvh_source[PRLP2DUP_BVH_SOURCE_MAX];
    int gate_last_passed;
    int gate_last_blocked;
} PRLP2DUP_State;

static PRLP2DUP_State prlp2dup_state;

static unsigned long prlp2dup_strlen(const char *s)
{
    unsigned long n;
    n = 0UL;
    if (s == 0) return 0UL;
    while (s[n] != '\0') ++n;
    return n;
}

static void prlp2dup_copy(char *dst, const char *src, unsigned long cap)
{
    unsigned long i;
    if (dst == 0 || cap == 0UL) return;
    if (src == 0) src = "";
    i = 0UL;
    while (i + 1UL < cap && src[i] != '\0') {
        dst[i] = src[i];
        ++i;
    }
    dst[i] = '\0';
}

static void prlp2dup_log(const char *text)
{
    if (prlp2dup_state.host.log != 0) prlp2dup_state.host.log(prlp2dup_state.host.user, text);
}

static void prlp2dup_set_int(const char *key, long value)
{
    if (prlp2dup_state.host.set_int != 0) prlp2dup_state.host.set_int(prlp2dup_state.host.user, key, value);
}

static void prlp2dup_set_str(const char *key, const char *value)
{
    if (prlp2dup_state.host.set_str != 0) prlp2dup_state.host.set_str(prlp2dup_state.host.user, key, value);
}

static void prlp2dup_refresh_status(void)
{
    prlp2dup_state.ready_count = 0;
    if (prlp2dup_state.ok_gscreen) ++prlp2dup_state.ready_count;
    if (prlp2dup_state.ok_screenlang) ++prlp2dup_state.ready_count;
    if (prlp2dup_state.ok_gmenu) ++prlp2dup_state.ready_count;
    if (prlp2dup_state.ok_lumi) ++prlp2dup_state.ready_count;
    if (prlp2dup_state.ok_luv) ++prlp2dup_state.ready_count;
    if (prlp2dup_state.ok_gkinv) ++prlp2dup_state.ready_count;
    if (prlp2dup_state.ok_items) ++prlp2dup_state.ready_count;
    if (prlp2dup_state.ok_pbb2d) ++prlp2dup_state.ready_count;
    if (prlp2dup_state.ok_gv2d) ++prlp2dup_state.ready_count;
    if (prlp2dup_state.ok_gatecore) ++prlp2dup_state.ready_count;
    if (prlp2dup_state.ok_bvh) ++prlp2dup_state.ready_count;
    if (prlp2dup_state.ok_gbar) ++prlp2dup_state.ready_count;
    if (prlp2dup_state.ok_fluidum) ++prlp2dup_state.ready_count;
    prlp2dup_state.ready = (prlp2dup_state.ready_count == PRLP2DUP_LIB_COUNT) ? 1 : 0;
    PRLP2DUP_SNPRINTF(prlp2dup_state.status, sizeof(prlp2dup_state.status),
                  "upgrade-pack %d/%d ready | inv=%u | bolts=%d | vision=%d | gates=%d",
                  prlp2dup_state.ready_count,
                  PRLP2DUP_LIB_COUNT,
                  (unsigned int)gkinv_count_item(&prlp2dup_state.inv, 1u),
                  pbb2d_count_active(&prlp2dup_state.projectile_core),
                  prlp2dup_state.vision_query.detected,
                  prlp2dup_state.ok_gatecore);
    prlp2dup_state.status[sizeof(prlp2dup_state.status) - 1UL] = '\0';
}

static void prlp2dup_publish_static_flags(void)
{
    prlp2dup_set_int("lib.gscreen89.vendor", 1L);
    prlp2dup_set_int("lib.screenlang.vendor", 1L);
    prlp2dup_set_int("lib.gmenu89.vendor", 1L);
    prlp2dup_set_int("lib.lumi_script.vendor", 1L);
    prlp2dup_set_int("lib.bvh.vendor", 1L);
    prlp2dup_set_int("lib.gbar89.vendor", 1L);
    prlp2dup_set_int("lib.luvscript.vendor", 1L);
    prlp2dup_set_int("lib.gkinv.vendor", 1L);
    prlp2dup_set_int("lib.pbb_item_system.vendor", 1L);
    prlp2dup_set_int("lib.pbb2d.vendor", 1L);
    prlp2dup_set_int("lib.giffy_vision2d.vendor", 1L);
    prlp2dup_set_int("lib.gatecore.vendor", 1L);
    prlp2dup_set_int("lib.actor_system89.vendor", 1L);
    prlp2dup_set_int("lib.equipment_system89.vendor", 1L);
    prlp2dup_set_int("lib.var_manager89.vendor", 1L);
    prlp2dup_set_int("lib.var_dsl89.vendor", 1L);
    prlp2dup_set_int("lib.var_runtime89.vendor", 1L);
    prlp2dup_set_int("lib.invariantSpecialoperations_89.vendor", 1L);
    prlp2dup_set_int("lib.gfaction89.vendor", 1L);
    prlp2dup_set_int("lib.class_manager89.vendor", 1L);
    prlp2dup_set_int("lib.thing_system89.vendor", 1L);
    prlp2dup_set_int("lib.geder_truth_gate_pipeline.vendor", 1L);
    prlp2dup_set_int("lib.cycler89.vendor", 1L);
    prlp2dup_set_int("lib.conf_total.vendor", 1L);
    prlp2dup_set_int("lib.scanemu89.vendor", 1L);
    prlp2dup_set_int("lib.condor_evact89.vendor", 1L);
    prlp2dup_set_int("lib.gbar89_visual_v04.vendor", 1L);
    prlp2dup_set_str("thing_system89.identity", "isolated_optional_not_ecs_entity");
    prlp2dup_set_int("lib.tlptl.vendor", 1L);
    prlp2dup_set_str("dsl.rpyl.role", "boot_orchestrator");
    prlp2dup_set_str("dsl.ddsl2.role", "gameplay_rules_input_action_logic");
    prlp2dup_set_str("dsl.gfo.role", "objects_lifecycle");
    prlp2dup_set_str("dsl.fpi.role", "enemy_ai_fsm");
    prlp2dup_set_str("dsl.hbx.role", "combat_hitboxes_hurtboxes");
    prlp2dup_set_str("dsl.gravscript.role", "physics_profiles");
    prlp2dup_set_str("dsl.bvh.role", "hud");
    prlp2dup_set_str("dsl.screenlang.role", "screens");
    prlp2dup_set_str("dsl.lumi.role", "menus");
    prlp2dup_set_str("dsl.luvscript.role", "pickupables_inventory_use");
    prlp2dup_set_str("dsl.nakama.role", "2d_camera_creation_configuration");
    prlp2dup_set_str("dsl.skyhigh.role", "contextual_control_profiles");
    prlp2dup_set_str("dsl.tlptl.role", "door_gate_scripting");
    prlp2dup_set_str("dsl.gatecore.role", "door_gate_logical_actuator");
    prlp2dup_set_str("dsl.atln.role", "cutscene_animation_tweening");
    prlp2dup_set_str("dsl.nem.role", "cutscene_event_narrative_support");
    prlp2dup_set_str("dsl.vnglutoneu.role", "dialogue_cutscene_layer");
    prlp2dup_set_str("dsl.vnrb.role", "cutscene_narrative_state_rollback");
    prlp2dup_set_int("upgrade_pack.vendor_count", (long)PRLP2DUP_LIB_COUNT);
    prlp2dup_set_str("upgrade_pack.integration", "bridge-adapter-v1");
}

static void prlp2dup_publish_runtime_flags(void)
{
    PBB2D_Stats stats;
    pbb2d_get_stats(&prlp2dup_state.projectile_core, &stats);
    prlp2dup_set_int("upgrade_pack.ready", (long)prlp2dup_state.ready);
    prlp2dup_set_int("upgrade_pack.ready_count", (long)prlp2dup_state.ready_count);
    prlp2dup_set_str("upgrade_pack.status", prlp2dup_state.status);
    prlp2dup_set_int("upgrade_pack.screenlang.ready", (long)prlp2dup_state.ok_screenlang);
    prlp2dup_set_int("upgrade_pack.gscreen89.ready", (long)prlp2dup_state.ok_gscreen);
    prlp2dup_set_int("upgrade_pack.gmenu89.ready", (long)prlp2dup_state.ok_gmenu);
    prlp2dup_set_int("upgrade_pack.lumi.ready", (long)prlp2dup_state.ok_lumi);
    prlp2dup_set_int("upgrade_pack.bvh.ready", (long)prlp2dup_state.ok_bvh);
    prlp2dup_set_int("upgrade_pack.gbar89.ready", (long)prlp2dup_state.ok_gbar);
    prlp2dup_set_int("upgrade_pack.fluidum.ready", (long)prlp2d_fluidum_services_ready());
    prlp2dup_set_int("upgrade_pack.fluidum.ready_count", (long)prlp2d_fluidum_services_ready_count());
    prlp2dup_set_str("upgrade_pack.fluidum.status", prlp2d_fluidum_services_status());
    prlp2dup_set_int("upgrade_pack.luvscript.ready", (long)prlp2dup_state.ok_luv);
    prlp2dup_set_int("upgrade_pack.gkinv.ready", (long)prlp2dup_state.ok_gkinv);
    prlp2dup_set_int("upgrade_pack.items.ready", (long)prlp2dup_state.ok_items);
    prlp2dup_set_int("upgrade_pack.pbb2d.ready", (long)prlp2dup_state.ok_pbb2d);
    prlp2dup_set_int("upgrade_pack.vision.ready", (long)prlp2dup_state.ok_gv2d);
    prlp2dup_set_int("upgrade_pack.gatecore.ready", (long)prlp2dup_state.ok_gatecore);
    prlp2dup_set_int("upgrade_pack.gatecore.last_passed", (long)prlp2dup_state.gate_last_passed);
    prlp2dup_set_int("upgrade_pack.gatecore.last_blocked", (long)prlp2dup_state.gate_last_blocked);
    prlp2dup_set_str("upgrade_pack.gatecore.pending_room", prlp2dup_state.gate_result.pending_room);
    prlp2dup_set_str("upgrade_pack.gatecore.message", prlp2dup_state.gate_result.message);
    prlp2dup_set_int("upgrade_pack.inventory.medkits", (long)gkinv_count_item(&prlp2dup_state.inv, 1u));
    prlp2dup_set_int("upgrade_pack.items.world_active", (long)pbb_item_count_active(&prlp2dup_state.item_world));
    prlp2dup_set_int("upgrade_pack.projectiles.active", (long)stats.active_count);
    prlp2dup_set_int("upgrade_pack.projectiles.spawned", (long)stats.total_spawn_count);
    prlp2dup_set_int("upgrade_pack.projectiles.game_spawned", (long)prlp2dup_state.game_projectile_spawned);
    prlp2dup_set_int("upgrade_pack.projectiles.last_id", (long)prlp2dup_state.game_projectile_last_id);
    prlp2dup_set_int("upgrade_pack.pause.open", (long)prlp2dup_state.pause_open);
    prlp2dup_set_int("upgrade_pack.vision.detected", (long)prlp2dup_state.vision_query.detected);
    prlp2dup_set_int("upgrade_pack.vision.best_target", (long)prlp2dup_state.vision_query.best_target_id);
    prlp2dup_set_int("upgrade_pack.vision.suspicion", (long)gv2d_fx_to_int(prlp2dup_state.vision_memory.suspicion));
    prlp2dup_set_int("upgrade_pack.vision.debug", (long)prlp2dup_state.vision_debug_enabled);
    prlp2dup_set_int("upgrade_pack.vision.zombie_x", (long)prlp2dup_state.zombie_x);
    prlp2dup_set_int("upgrade_pack.vision.zombie_y", (long)prlp2dup_state.zombie_y);
    prlp2dup_set_int("upgrade_pack.vision.player_x", (long)prlp2dup_state.player_x);
    prlp2dup_set_int("upgrade_pack.vision.player_y", (long)prlp2dup_state.player_y);
    prlp2dup_set_int("upgrade_pack.pickups.interact_count", (long)prlp2dup_state.pickup_interact_count);
    prlp2dup_set_int("upgrade_pack.pickups.touch_count", (long)prlp2dup_state.pickup_touch_count);
    prlp2dup_set_int("upgrade_pack.pickups.last_item", (long)prlp2dup_state.pickup_last_item_id);
    prlp2dup_set_int("upgrade_pack.pickups.last_gkinv_item", (long)prlp2dup_state.pickup_last_added_item_id);
    prlp2dup_set_int("upgrade_pack.pickups.last_qty", (long)prlp2dup_state.pickup_last_added_qty);
}

static void prlp2dup_boot_gscreen(void)
{
    int root;
    int style;
    int title;
    int panel;
    int label;

    gs89_init(&prlp2dup_state.screen, 640, 360);
    style = gs89_style_create(&prlp2dup_state.screen);
    if (style > 0) {
        (void)gs89_style_set_box(&prlp2dup_state.screen, style, 0x181A28UL, 0x262B44UL, 0x10121AUL, 0xFF7AD9UL);
        (void)gs89_style_set_text(&prlp2dup_state.screen, style, 0xF8F0FFUL, 0x999999UL, 4, 4);
        (void)gs89_style_set_bar(&prlp2dup_state.screen, style, 0x30364DUL, 0x77FFAAUL);
    }
    prlp2dup_state.screen_id = gs89_screen_create(&prlp2dup_state.screen, "upgrade_pack", 90, 0);
    root = gs89_screen_root(&prlp2dup_state.screen, prlp2dup_state.screen_id);
    title = gs89_window(&prlp2dup_state.screen, root, 398, 10, 232, 58, "G2 Upgrade Pack");
    panel = title > 0 ? title : root;
    label = gs89_label(&prlp2dup_state.screen, panel, 8, 18, 212, 14, "vendor bridge booting");
    prlp2dup_state.status_label_id = label;
    prlp2dup_state.bar_id = gs89_bar(&prlp2dup_state.screen, panel, 8, 36, 212, 8, 0, PRLP2DUP_LIB_COUNT, 0, 0);
    if (style > 0) {
        (void)gs89_widget_set_style(&prlp2dup_state.screen, panel, style);
        (void)gs89_widget_set_style(&prlp2dup_state.screen, label, style);
        (void)gs89_widget_set_style(&prlp2dup_state.screen, prlp2dup_state.bar_id, style);
    }
    (void)gs89_screen_show(&prlp2dup_state.screen, prlp2dup_state.screen_id);
    gs89_layout(&prlp2dup_state.screen);
    prlp2dup_state.ok_gscreen = (prlp2dup_state.screen_id > 0 && label > 0 && prlp2dup_state.bar_id > 0) ? 1 : 0;
}

static void prlp2dup_boot_screenlang(void)
{
    const char *source;
    int rc;

    source =
        "screen upgrade_status():\n"
        "    frame xpos 398 ypos 10 background \"panel\":\n"
        "        vbox spacing 4:\n"
        "            text \"G2 Upgrade Pack\" size 14 color \"#ffeeff\"\n"
        "            textbutton \"Inventory\" action Return(\"inventory\")\n";

    sldsl_build_default_registry(&prlp2dup_state.sl_registry);
    sldsl_parse_options_renpy_subset(&prlp2dup_state.sl_options);
    sldsl_ast_init(&prlp2dup_state.sl_ast);
    sldsl_program_init(&prlp2dup_state.sl_program);
    sldsl_diag_init(&prlp2dup_state.sl_diags);
    rc = sldsl_build_program(&prlp2dup_state.sl_registry, source, &prlp2dup_state.sl_options,
                             &prlp2dup_state.sl_ast, &prlp2dup_state.sl_program, &prlp2dup_state.sl_diags);
    prlp2dup_state.ok_screenlang = (rc == SLDSL_OK) ? 1 : 0;
}


static void prlp2dup_bvh_on_begin(void *user, int entity_kind, const char *name)
{
    (void)name;
    if (user == 0) return;
    if (entity_kind == BVH_ENTITY_NODE || entity_kind == BVH_ENTITY_GROUP || entity_kind == BVH_ENTITY_HUD) {
        PRLP2DUP_State *st = (PRLP2DUP_State *)user;
        st->bvh_node_count++;
    }
}

static void prlp2dup_bvh_on_end(void *user, int entity_kind)
{
    (void)user;
    (void)entity_kind;
}

static void prlp2dup_bvh_on_prop(void *user, const char *key, const char *raw, const BVH_Value *value)
{
    PRLP2DUP_State *st;
    (void)raw;
    (void)value;
    st = (PRLP2DUP_State *)user;
    if (st == 0 || key == 0) return;
    if (strcmp(key, "bar") == 0 || strcmp(key, "meter") == 0) st->bvh_bar_count++;
}

static void prlp2dup_boot_bvh_gbar(void)
{
    BVH_Error err;
    BVH_RuntimeCallbacks cb;
    GBar89_Meter probe;
    long validation;
    memset(&err, 0, sizeof(err));
    memset(&cb, 0, sizeof(cb));
    bvh_context_init(&prlp2dup_state.bvh_ctx);
    prlp2dup_state.bvh_node_count = 0;
    prlp2dup_state.bvh_bar_count = 0;
    /* Minimal authored HUD source. This intentionally mirrors game/hud/main.bhud,
       but uses standard BVH properties so the bytecode path is exercised. */
    PRLP2DUP_SNPRINTF(prlp2dup_state.bvh_source, sizeof(prlp2dup_state.bvh_source),
                  "hud main\n"
                  "-=)\n"
                  "  node active_hp\n"
                  "  -=)\n"
                  "    kind bar\n"
                  "    range 0..100\n"
                  "    anchor top_left\n"
                  "  (=-\n"
                  "  node weapon_energy\n"
                  "  -=)\n"
                  "    kind bar\n"
                  "    range 0..100\n"
                  "    anchor top_left\n"
                  "  (=-\n"
                  "(=-\n");
    cb.on_begin = prlp2dup_bvh_on_begin;
    cb.on_end = prlp2dup_bvh_on_end;
    cb.on_prop = prlp2dup_bvh_on_prop;
    prlp2dup_state.ok_bvh = (bvh_run_string(&prlp2dup_state.bvh_ctx, prlp2dup_state.bvh_source, &cb, &prlp2dup_state, &err) != 0) ? 1 : 0;
    gbar89_init(&probe);
    gbar89_set_rect(&probe, 8, 8, 96, 10);
    gbar89_set_range(&probe, 0, 100);
    gbar89_set_value(&probe, 75);
    validation = gbar89_validate_meter(&probe);
    prlp2dup_state.ok_gbar = (validation == GBAR89_VALIDATE_OK) ? 1 : 0;
}

static void prlp2dup_gbar_draw_rect(void *user, int x, int y, int w, int h, unsigned long rgba)
{
    const PRLP2DUP_DrawApi *draw;
    draw = (const PRLP2DUP_DrawApi *)user;
    if (draw != 0 && draw->draw_rect != 0) draw->draw_rect(draw->user, x, y, w, h, rgba);
}

static void prlp2dup_gbar_draw_line(void *user, int x1, int y1, int x2, int y2, unsigned long rgba)
{
    const PRLP2DUP_DrawApi *draw;
    draw = (const PRLP2DUP_DrawApi *)user;
    if (draw != 0 && draw->draw_line != 0) draw->draw_line(draw->user, x1, y1, x2, y2, rgba);
}

static void prlp2dup_gbar_draw_text(void *user, int x, int y, const char *text, unsigned long rgba)
{
    const PRLP2DUP_DrawApi *draw;
    draw = (const PRLP2DUP_DrawApi *)user;
    if (draw != 0 && draw->draw_text != 0) draw->draw_text(draw->user, x, y, text, rgba);
}

static void prlp2dup_boot_gmenu(void)
{
    int start_item;
    int options_item;

    gmenu_init(&prlp2dup_state.menu);
    prlp2dup_state.menu_toggle = 1;
    prlp2dup_state.menu_quality = 2;
    prlp2dup_state.menu_id = gmenu_create_menu(&prlp2dup_state.menu, "pause_upgrade");
    if (prlp2dup_state.menu_id >= 0) {
        (void)gmenu_set_menu_layout(&prlp2dup_state.menu, prlp2dup_state.menu_id, GMENU_LAYOUT_VERTICAL);
        (void)gmenu_set_menu_rect(&prlp2dup_state.menu, prlp2dup_state.menu_id,
                                  gmenu_fx_from_int(8), gmenu_fx_from_int(8),
                                  gmenu_fx_from_int(180), gmenu_fx_from_int(96));
        start_item = gmenu_add_action(&prlp2dup_state.menu, prlp2dup_state.menu_id, "Resume", 100);
        options_item = gmenu_add_int_slider(&prlp2dup_state.menu, prlp2dup_state.menu_id, "Quality",
                                            &prlp2dup_state.menu_quality, 0, 3, 1, prlp2dup_state.menu_quality);
        (void)gmenu_add_toggle(&prlp2dup_state.menu, prlp2dup_state.menu_id, "Inventory HUD", &prlp2dup_state.menu_toggle, 1);
        (void)gmenu_set_current(&prlp2dup_state.menu, prlp2dup_state.menu_id);
        if (start_item >= 0) (void)gmenu_select_item(&prlp2dup_state.menu, prlp2dup_state.menu_id, start_item);
        if (options_item >= 0) (void)gmenu_set_item_help(&prlp2dup_state.menu, options_item, "Driven by lumi_script later");
    }
    prlp2dup_state.ok_gmenu = (gmenu_validate(&prlp2dup_state.menu) == GMENU_OK) ? 1 : 0;
}

static void prlp2dup_lumi_log(void *user, int level, const char *msg, lumi_u32 len)
{
    (void)user;
    (void)level;
    (void)msg;
    (void)len;
}

static void prlp2dup_boot_lumi(void)
{
    const char *source;
    int rc;

    source =
        "app PRLP2DUpgrade\n"
        "scene Main\n"
        "begin\n"
        "  let ready = true\n"
        "  show text \"gmenu89 online\"\n"
        "  if ready then button \"Options\" -> go Options\n"
        "end\n"
        "scene Options\n"
        "begin\n"
        "  show text \"ultracool\"\n"
        "end\n";

    lumi_api_init(&prlp2dup_state.lumi_ws, prlp2dup_lumi_log, 0);
    rc = lumi_api_compile_and_run(&prlp2dup_state.lumi_ws, source, (lumi_u32)prlp2dup_strlen(source), "Main");
    prlp2dup_state.ok_lumi = (rc == LUMI_OK) ? 1 : 0;
}

static luv_result prlp2dup_luv_host_cmd(void *user, luv_str verb, int argc, const luv_value *argv, luv_value *out)
{
    (void)user;
    (void)verb;
    (void)argc;
    (void)argv;
    if (out != LUV_NULL) *out = luv_val_none();
    return LUV_OK;
}

static luv_result prlp2dup_luv_host_input(void *user, luv_str name, luv_str type, luv_value *out)
{
    (void)user;
    (void)name;
    (void)type;
    if (out != LUV_NULL) *out = luv_val_int(1);
    return LUV_OK;
}

static luv_result prlp2dup_luv_host_pget(void *user, luv_str key, luv_value *out)
{
    (void)user;
    (void)key;
    if (out != LUV_NULL) *out = luv_val_none();
    return LUV_ERR_NOT_FOUND;
}

static luv_result prlp2dup_luv_host_pset(void *user, luv_str key, luv_value value)
{
    (void)user;
    (void)key;
    (void)value;
    return LUV_OK;
}

static void prlp2dup_luv_host_log(void *user, int level, luv_str msg)
{
    (void)user;
    (void)level;
    (void)msg;
}

static void prlp2dup_boot_luv(void)
{
    const char *source;
    luv_program *program;
    luv_host host;
    luv_vm_config cfg;
    luv_value score;
    luv_result rc;

    source =
        "remember highscore = 7\n"
        "set score = 0\n"
        "when score < 10\n"
        "  add 1 to score\n"
        "end\n"
        "function heal target amount\n"
        "  add amount to target.health\n"
        "end\n"
        "do heal player 3\n";

    luv_init(&prlp2dup_state.luv_ctx, prlp2dup_state.luv_parse_mem, (luv_size)sizeof(prlp2dup_state.luv_parse_mem));
    program = LUV_NULL;
    rc = luv_parse(&prlp2dup_state.luv_ctx, source, 0, &program);
    if (rc != LUV_OK || program == LUV_NULL) {
        prlp2dup_state.ok_luv = 0;
        return;
    }

    host.user = LUV_NULL;
    host.on_command = prlp2dup_luv_host_cmd;
    host.on_input = prlp2dup_luv_host_input;
    host.persist_get = prlp2dup_luv_host_pget;
    host.persist_set = prlp2dup_luv_host_pset;
    host.log = prlp2dup_luv_host_log;

    cfg.var_capacity = 128;
    cfg.call_depth = 8;
    cfg.stack_capacity = 256;
    cfg.registry_capacity = 128;
    cfg.bytecode_capacity = 1024;
    cfg.function_capacity = 64;
    cfg.event_capacity = 64;
    cfg.symbol_capacity = 128;
    cfg.loop_limit = LUV_DEFAULT_LOOP_LIMIT;

    rc = luv_vm_init(&prlp2dup_state.luv_vm_runtime, prlp2dup_state.luv_vm_mem, (luv_size)sizeof(prlp2dup_state.luv_vm_mem), cfg, host);
    if (rc != LUV_OK) {
        prlp2dup_state.ok_luv = 0;
        return;
    }
    rc = luv_vm_load(&prlp2dup_state.luv_vm_runtime, program);
    if (rc != LUV_OK) {
        prlp2dup_state.ok_luv = 0;
        return;
    }
    rc = luv_vm_run(&prlp2dup_state.luv_vm_runtime);
    if (rc != LUV_OK) {
        prlp2dup_state.ok_luv = 0;
        return;
    }
    rc = luv_vm_get(&prlp2dup_state.luv_vm_runtime, luv_str_lit("score"), &score);
    prlp2dup_state.ok_luv = (rc == LUV_OK && score.kind == LUV_VAL_INT && score.as.i == 1) ? 1 : 0;
}

static void prlp2dup_boot_inventory(void)
{
    gkinv_u16 out_index;
    int rc;

    memset(prlp2dup_state.inv_defs, 0, sizeof(prlp2dup_state.inv_defs));
    prlp2dup_state.inv_defs[0].id = 1u;
    prlp2dup_state.inv_defs[0].name = "medkit";
    prlp2dup_state.inv_defs[0].max_stack = 9u;
    prlp2dup_state.inv_defs[0].grid_w = 1u;
    prlp2dup_state.inv_defs[0].grid_h = 1u;
    prlp2dup_state.inv_defs[0].flags = GKINV_ITEM_STACKABLE | GKINV_ITEM_CONSUMABLE | GKINV_ITEM_USABLE;
    prlp2dup_state.inv_defs[0].category_mask = GKINV_CAT_CONSUMABLE;
    prlp2dup_state.inv_defs[0].weight = GKINV_FX_FROM_INT(1);

    prlp2dup_state.inv_defs[1].id = 2u;
    prlp2dup_state.inv_defs[1].name = "bolt_ammo";
    prlp2dup_state.inv_defs[1].max_stack = 99u;
    prlp2dup_state.inv_defs[1].grid_w = 1u;
    prlp2dup_state.inv_defs[1].grid_h = 1u;
    prlp2dup_state.inv_defs[1].flags = GKINV_ITEM_STACKABLE;
    prlp2dup_state.inv_defs[1].category_mask = GKINV_CAT_AMMO;
    prlp2dup_state.inv_defs[1].weight = GKINV_FX_FROM_INT(0);

    prlp2dup_state.inv_defs[2].id = 3u;
    prlp2dup_state.inv_defs[2].name = "security_card";
    prlp2dup_state.inv_defs[2].max_stack = 1u;
    prlp2dup_state.inv_defs[2].grid_w = 1u;
    prlp2dup_state.inv_defs[2].grid_h = 1u;
    prlp2dup_state.inv_defs[2].flags = GKINV_ITEM_KEY | GKINV_ITEM_UNIQUE;
    prlp2dup_state.inv_defs[2].category_mask = GKINV_CAT_KEY;
    prlp2dup_state.inv_defs[2].weight = GKINV_FX_FROM_INT(0);

    prlp2dup_state.inv_db.items = prlp2dup_state.inv_defs;
    prlp2dup_state.inv_db.count = 3u;

    gkinv_container_init(&prlp2dup_state.inv, prlp2dup_state.inv_slots, PRLP2DUP_INV_SLOT_COUNT,
                         GKINV_CONT_STACKS | GKINV_CONT_GRID | GKINV_CONT_ALLOW_SWAP | GKINV_CONT_ALLOW_PARTIAL);
    gkinv_container_set_grid(&prlp2dup_state.inv, 8u, 4u);
    gkinv_container_set_limits(&prlp2dup_state.inv, GKINV_CAT_ANY, GKINV_FX_FROM_INT(50));
    out_index = 0u;
    rc = gkinv_add_item(&prlp2dup_state.inv_db, &prlp2dup_state.inv, 1u, 2u, &out_index);
    if (rc == GKINV_OK) rc = gkinv_add_item(&prlp2dup_state.inv_db, &prlp2dup_state.inv, 2u, 24u, &out_index);
    if (rc == GKINV_OK) rc = gkinv_add_item(&prlp2dup_state.inv_db, &prlp2dup_state.inv, 3u, 1u, &out_index);
    prlp2dup_state.ok_gkinv = (rc == GKINV_OK && gkinv_validate_container(&prlp2dup_state.inv_db, &prlp2dup_state.inv) == GKINV_OK) ? 1 : 0;
}

static int prlp2dup_item_action_gate(PBB_ItemWorld *world, int actor_id,
                                  int item_id, int hook, void *user)
{
    const PBB_Item *item;
    gkinv_ItemStack stack;
    (void)actor_id;
    (void)user;
    if (world == 0) return 0;
    if (hook != PBB_ITEM_HOOK_INTERACT) return 1;
    item = pbb_item_get_const(world, item_id);
    if (item == 0 || item->def_id != prlp2dup_state.item_def_medkit) return 1;
    memset(&stack, 0, sizeof(stack));
    stack.item_id = 1u;
    stack.quantity = 1u;
    return gkinv_can_add_stack(&prlp2dup_state.inv_db, &prlp2dup_state.inv, &stack) == GKINV_OK;
}

static void prlp2dup_boot_items(void)
{
    int effect;

    pbb_item_world_init(&prlp2dup_state.item_world);
    pbb_item_world_set_recycle_consumed(&prlp2dup_state.item_world, 1);
    pbb_item_world_set_action_gate(&prlp2dup_state.item_world, prlp2dup_item_action_gate, 0);
    prlp2dup_state.item_actor_id = pbb_item_actor_create(&prlp2dup_state.item_world,
                                                     PBB_ACTOR_CLASS_PLAYER,
                                                     1UL,
                                                     PBB_FIXED_FROM_INT(80),
                                                     PBB_FIXED_FROM_INT(120),
                                                     PBB_FIXED_FROM_INT(8),
                                                     PBB_FIXED_FROM_INT(8));
    prlp2dup_state.item_def_medkit = pbb_item_def_create(&prlp2dup_state.item_world, "medkit_world");
    if (prlp2dup_state.item_def_medkit >= 0) {
        (void)pbb_item_def_set_defaults(&prlp2dup_state.item_world,
                                        prlp2dup_state.item_def_medkit,
                                        PBB_ITEMF_ACTIVE | PBB_ITEMF_VISIBLE | PBB_ITEMF_TOUCHABLE | PBB_ITEMF_INTERACTABLE | PBB_ITEMF_DROPPABLE,
                                        1,
                                        PBB_FIXED_FROM_INT(4),
                                        PBB_FIXED_FROM_INT(4));
        (void)pbb_item_def_set_category(&prlp2dup_state.item_world, prlp2dup_state.item_def_medkit, PBB_ITEM_CATEGORY_PICKUP | PBB_ITEM_CATEGORY_USABLE);
        effect = pbb_item_effect_add(&prlp2dup_state.item_world, PBB_EFFECT_ADD_ACTOR_VAR, 1, 1, 0, 0, 0, 0);
        if (effect >= 0) (void)pbb_item_def_set_effect_block(&prlp2dup_state.item_world, prlp2dup_state.item_def_medkit, PBB_ITEM_HOOK_INTERACT, effect, 1);
    }
    prlp2dup_state.item_spawn_id = pbb_item_spawn(&prlp2dup_state.item_world,
                                              prlp2dup_state.item_def_medkit,
                                              PBB_FIXED_FROM_INT(142),
                                              PBB_FIXED_FROM_INT(120),
                                              1);
    if (prlp2dup_state.item_actor_id >= 0) {
        (void)pbb_item_actor_set_masks(&prlp2dup_state.item_world, prlp2dup_state.item_actor_id, PBB_ITEM_CATEGORY_ANY, PBB_ITEM_CATEGORY_ANY);
    }
    prlp2dup_state.ok_items = (prlp2dup_state.item_actor_id >= 0 && prlp2dup_state.item_spawn_id >= 0 && pbb_item_count_active(&prlp2dup_state.item_world) > 0) ? 1 : 0;
}

static void prlp2dup_setup_pbb2d_def(void)
{
    PBB2D_ProjectileDef def;

    pbb2d_def_clear(&def);
    def.type_id = PRLP2DUP_PROJ_SPARK;
    def.move_type = PBB2D_MOVE_LINEAR;
    def.shape = PBB2D_SHAPE_CIRCLE;
    def.radius = PBB2D_FP_FROM_INT(2);
    def.w = PBB2D_FP_FROM_INT(4);
    def.h = PBB2D_FP_FROM_INT(4);
    def.speed = PBB2D_FP_FROM_INT(3);
    def.life = 90;
    def.damage = 1;
    def.layer_mask = 1;
    def.collision_category = PBB2D_COLLISION_CATEGORY_PROJECTILE;
    def.collision_mask = PBB2D_COLLISION_CATEGORY_HURTBOX | PBB2D_COLLISION_CATEGORY_WORLD;
    def.tag_mask = PBB2D_TAG_0;
    def.on_world = PBB2D_RESPONSE_DESTROY;
    def.on_object = PBB2D_RESPONSE_DESTROY;
    def.on_life = PBB2D_RESPONSE_DESTROY;
    (void)pbb2d_set_def(&prlp2dup_state.projectile_core, PRLP2DUP_PROJ_SPARK, &def);
}

static void prlp2dup_boot_pbb2d(void)
{
    PBB2D_Projectile *p;

    memset(&prlp2dup_state.projectile_hooks, 0, sizeof(prlp2dup_state.projectile_hooks));
    pbb2d_context_init(&prlp2dup_state.projectile_core, &prlp2dup_state.projectile_hooks);
    prlp2dup_setup_pbb2d_def();
    p = pbb2d_spawn_type(&prlp2dup_state.projectile_core,
                         PRLP2DUP_PROJ_SPARK,
                         PRLP2DUP_OWNER_SYSTEM,
                         0,
                         PBB2D_FP_FROM_INT(24),
                         PBB2D_FP_FROM_INT(24),
                         PBB2D_FP_ONE,
                         0);
    pbb2d_update(&prlp2dup_state.projectile_core);
    prlp2dup_state.ok_pbb2d = (p != 0 && pbb2d_count_active(&prlp2dup_state.projectile_core) > 0) ? 1 : 0;
}


static void prlp2dup_gate_on_pass(GK_Context *ctx, const GK_Gate *gate, const GK_GateResult *result, void *user)
{
    (void)ctx;
    (void)gate;
    (void)result;
    (void)user;
}

static void prlp2dup_gate_on_block(GK_Context *ctx, const GK_Gate *gate, const GK_GateResult *result, void *user)
{
    (void)ctx;
    (void)gate;
    (void)result;
    (void)user;
}

static void prlp2dup_gate_on_message(GK_Context *ctx, const char *text, void *user)
{
    (void)ctx;
    (void)user;
    prlp2dup_set_str("gatecore.host.message", text ? text : "");
}

static void prlp2dup_gate_on_name(GK_Context *ctx, const char *name, void *user)
{
    (void)ctx;
    (void)name;
    (void)user;
}

static void prlp2dup_boot_gatecore(void)
{
    GK_Host host;
    GK_Gate *gate;
    GK_Error err;
    int rc;

    gk_context_init(&prlp2dup_state.gate_ctx);
    gk_host_init(&host);
    host.on_gate_pass = prlp2dup_gate_on_pass;
    host.on_gate_block = prlp2dup_gate_on_block;
    host.on_message = prlp2dup_gate_on_message;
    host.on_sound = prlp2dup_gate_on_name;
    host.on_anim = prlp2dup_gate_on_name;
    host.on_room_pending = prlp2dup_gate_on_name;
    host.user = 0;
    gk_context_set_host(&prlp2dup_state.gate_ctx, &host);

    gate = gk_context_add_gate(&prlp2dup_state.gate_ctx, "demo_lab_door");
    if (gate == 0) {
        prlp2dup_state.ok_gatecore = 0;
        return;
    }
    gk_gate_set_rooms(gate, "rm_demo", "rm_lab");
    gk_gate_set_state(gate, GK_GATE_CLOSED);
    (void)gk_gate_require_item(gate, "security_card");
    (void)gk_gate_effect_pass_state(gate, GK_GATE_OPEN);
    (void)gk_gate_effect_pass_room(gate, "rm_lab");
    (void)gk_gate_effect_pass_message(gate, "Door accepted by GateCore");
    (void)gk_gate_effect_pass_sound(gate, "door_open");
    (void)gk_gate_effect_pass_anim(gate, "door_slide_open");
    (void)gk_gate_effect_block_message(gate, "Security card required");
    (void)gk_gate_effect_block_sound(gate, "door_locked");

    (void)gk_store_add_item(&prlp2dup_state.gate_ctx.store, "security_card");
    memset(&prlp2dup_state.gate_result, 0, sizeof(prlp2dup_state.gate_result));
    memset(&err, 0, sizeof(err));
    rc = gk_context_eval_gate(&prlp2dup_state.gate_ctx, "demo_lab_door", &prlp2dup_state.gate_result, &err);
    prlp2dup_state.gate_last_passed = prlp2dup_state.gate_result.passed;
    prlp2dup_state.gate_last_blocked = prlp2dup_state.gate_result.blocked;
    prlp2dup_state.ok_gatecore = (rc == GK_STATUS_OK && prlp2dup_state.gate_result.passed) ? 1 : 0;
}

static void prlp2dup_boot_vision(void)
{
    gv2d_sensor_defaults(&prlp2dup_state.vision_sensor);
    prlp2dup_state.zombie_id = 10;
    prlp2dup_state.player_x = 80;
    prlp2dup_state.player_y = 120;
    prlp2dup_state.player_w = 24;
    prlp2dup_state.player_h = 24;
    prlp2dup_state.player_dir = 0;
    prlp2dup_state.zombie_x = 300;
    prlp2dup_state.zombie_y = 120;
    prlp2dup_state.zombie_w = 24;
    prlp2dup_state.zombie_h = 24;
    prlp2dup_state.zombie_dir = 180;
    prlp2dup_state.vision_sensor.owner_id = 10;
    prlp2dup_state.vision_sensor.detect_mask = 1UL;
    prlp2dup_state.vision_sensor.flags = GV2D_SENSOR_SKIP_DISABLED | GV2D_SENSOR_USE_NEAR_360 | GV2D_SENSOR_USE_PERIPHERAL_CONE;
    prlp2dup_state.vision_sensor.origin = gv2d_vec2_make(gv2d_fx_from_int(312), gv2d_fx_from_int(132));
    prlp2dup_state.vision_sensor.forward = gv2d_vec2_make(-GV2D_FX_ONE, 0);
    prlp2dup_state.vision_sensor.range = gv2d_fx_from_int(96);
    prlp2dup_state.vision_sensor.near_range = gv2d_fx_from_int(12);
    prlp2dup_state.vision_sensor.peripheral_range = gv2d_fx_from_int(48);
    prlp2dup_state.vision_sensor.fov_tan = GV2D_TAN_FOV_90;
    prlp2dup_state.vision_sensor.peripheral_tan = GV2D_TAN_FOV_150;

    memset(prlp2dup_state.vision_targets, 0, sizeof(prlp2dup_state.vision_targets));
    prlp2dup_state.vision_targets[0].id = 20;
    prlp2dup_state.vision_targets[0].mask = 1UL;
    prlp2dup_state.vision_targets[0].center = gv2d_vec2_make(gv2d_fx_from_int(92), gv2d_fx_from_int(132));
    prlp2dup_state.vision_targets[0].radius = gv2d_fx_from_int(4);
    prlp2dup_state.vision_targets[1].id = 21;
    prlp2dup_state.vision_targets[1].mask = 1UL;
    prlp2dup_state.vision_targets[1].center = gv2d_vec2_make(gv2d_fx_from_int(-10), gv2d_fx_from_int(0));
    prlp2dup_state.vision_targets[1].radius = gv2d_fx_from_int(4);

    gv2d_memory_config_defaults(&prlp2dup_state.vision_mem_cfg);
    gv2d_memory_clear(&prlp2dup_state.vision_memory);
    gv2d_debug_stream_init(&prlp2dup_state.vision_debug, prlp2dup_state.vision_debug_items, 16);
    (void)gv2d_sensor_query(&prlp2dup_state.vision_sensor,
                            prlp2dup_state.vision_targets,
                            2,
                            0,
                            prlp2dup_state.vision_hits,
                            4,
                            &prlp2dup_state.vision_query);
    gv2d_memory_update_from_query(&prlp2dup_state.vision_memory,
                                  &prlp2dup_state.vision_mem_cfg,
                                  prlp2dup_state.vision_hits,
                                  &prlp2dup_state.vision_query);
    gv2d_debug_sensor(&prlp2dup_state.vision_debug, &prlp2dup_state.vision_sensor, 1UL);
    if (prlp2dup_state.vision_query.best_hit_index >= 0) {
        gv2d_debug_hit_ray(&prlp2dup_state.vision_debug,
                           &prlp2dup_state.vision_sensor,
                           &prlp2dup_state.vision_hits[prlp2dup_state.vision_query.best_hit_index],
                           2UL);
    }
    prlp2dup_state.ok_gv2d = (prlp2dup_state.vision_query.candidates >= 0) ? 1 : 0;
    prlp2dup_state.vision_debug_enabled = 0;
}

void prlp2d_upgrade_pack_init(const PRLP2DUP_Host *host)
{
    memset(&prlp2dup_state, 0, sizeof(prlp2dup_state));
    if (host != 0) prlp2dup_state.host = *host;
    prlp2dup_copy(prlp2dup_state.status, "upgrade-pack booting", sizeof(prlp2dup_state.status));
    prlp2dup_publish_static_flags();

    prlp2d_fluidum_services_init();
    prlp2dup_state.ok_fluidum = prlp2d_fluidum_services_ready();

    prlp2dup_boot_gscreen();
    prlp2dup_boot_screenlang();
    prlp2dup_boot_bvh_gbar();
    prlp2dup_boot_gmenu();
    prlp2dup_boot_lumi();
    prlp2dup_boot_luv();
    prlp2dup_boot_inventory();
    prlp2dup_boot_items();
    prlp2dup_boot_pbb2d();
    prlp2dup_boot_vision();
    prlp2dup_boot_gatecore();

    prlp2dup_state.initialized = 1;
    prlp2dup_refresh_status();
    if (prlp2dup_state.status_label_id > 0) (void)gs89_widget_set_text(&prlp2dup_state.screen, prlp2dup_state.status_label_id, prlp2dup_state.status);
    if (prlp2dup_state.bar_id > 0) (void)gs89_bar_set_value(&prlp2dup_state.screen, prlp2dup_state.bar_id, prlp2dup_state.ready_count);
    prlp2dup_publish_runtime_flags();
    if (prlp2dup_state.ready) prlp2dup_log("G2 upgrade pack bridge ready");
    else prlp2dup_log("G2 upgrade pack bridge booted with partial readiness");
}


static void prlp2dup_forward_from_degrees(int direction_deg, gv2d_fx *out_x, gv2d_fx *out_y)
{
    int d;
    d = direction_deg % 360;
    if (d < 0) d += 360;
    if (d >= 315 || d < 45) { if (out_x) *out_x = GV2D_FX_ONE; if (out_y) *out_y = 0; return; }
    if (d >= 45 && d < 135) { if (out_x) *out_x = 0; if (out_y) *out_y = -GV2D_FX_ONE; return; }
    if (d >= 135 && d < 225) { if (out_x) *out_x = -GV2D_FX_ONE; if (out_y) *out_y = 0; return; }
    if (out_x) *out_x = 0;
    if (out_y) *out_y = GV2D_FX_ONE;
}

static void prlp2dup_update_item_actor_from_player(void)
{
    if (prlp2dup_state.item_actor_id < 0) return;
    (void)pbb_item_actor_set_box(&prlp2dup_state.item_world,
                                 prlp2dup_state.item_actor_id,
                                 PBB_FIXED_FROM_INT(prlp2dup_state.player_x + prlp2dup_state.player_w / 2),
                                 PBB_FIXED_FROM_INT(prlp2dup_state.player_y + prlp2dup_state.player_h / 2),
                                 PBB_FIXED_FROM_INT((prlp2dup_state.player_w / 2) + 4),
                                 PBB_FIXED_FROM_INT((prlp2dup_state.player_h / 2) + 4));
}

static void prlp2dup_update_vision_from_game(void)
{
    gv2d_fx fx;
    gv2d_fx fy;
    if (!prlp2dup_state.initialized) return;
    prlp2dup_state.vision_sensor.owner_id = prlp2dup_state.zombie_id;
    prlp2dup_state.vision_sensor.origin = gv2d_vec2_make(gv2d_fx_from_int((long)(prlp2dup_state.zombie_x + prlp2dup_state.zombie_w / 2)),
                                                     gv2d_fx_from_int((long)(prlp2dup_state.zombie_y + prlp2dup_state.zombie_h / 2)));
    prlp2dup_forward_from_degrees(prlp2dup_state.zombie_dir, &fx, &fy);
    prlp2dup_state.vision_sensor.forward = gv2d_vec2_make(fx, fy);
    prlp2dup_state.vision_targets[0].id = 20;
    prlp2dup_state.vision_targets[0].mask = 1UL;
    prlp2dup_state.vision_targets[0].center = gv2d_vec2_make(gv2d_fx_from_int((long)(prlp2dup_state.player_x + prlp2dup_state.player_w / 2)),
                                                         gv2d_fx_from_int((long)(prlp2dup_state.player_y + prlp2dup_state.player_h / 2)));
    prlp2dup_state.vision_targets[0].radius = gv2d_fx_from_int((long)((prlp2dup_state.player_w + prlp2dup_state.player_h) / 4));
    gv2d_debug_stream_init(&prlp2dup_state.vision_debug, prlp2dup_state.vision_debug_items, 16);
    (void)gv2d_sensor_query(&prlp2dup_state.vision_sensor,
                            prlp2dup_state.vision_targets,
                            1,
                            0,
                            prlp2dup_state.vision_hits,
                            4,
                            &prlp2dup_state.vision_query);
    gv2d_memory_update_from_query(&prlp2dup_state.vision_memory,
                                  &prlp2dup_state.vision_mem_cfg,
                                  prlp2dup_state.vision_hits,
                                  &prlp2dup_state.vision_query);
    gv2d_debug_sensor(&prlp2dup_state.vision_debug, &prlp2dup_state.vision_sensor, 1UL);
    if (prlp2dup_state.vision_query.best_hit_index >= 0) {
        gv2d_debug_hit_ray(&prlp2dup_state.vision_debug,
                           &prlp2dup_state.vision_sensor,
                           &prlp2dup_state.vision_hits[prlp2dup_state.vision_query.best_hit_index],
                           2UL);
    }
}

void prlp2d_upgrade_pack_set_player_pose(int x, int y, int w, int h, int direction_deg)
{
    if (!prlp2dup_state.initialized) return;
    prlp2dup_state.player_x = x;
    prlp2dup_state.player_y = y;
    prlp2dup_state.player_w = w;
    prlp2dup_state.player_h = h;
    prlp2dup_state.player_dir = direction_deg;
    (void)prlp2d_fluidum_actor_sync(1, 1UL, 0UL, 1, 1, (long)x, (long)y, 0L);
    prlp2dup_update_item_actor_from_player();
}

void prlp2d_upgrade_pack_set_zombie_pose(int zombie_id, int x, int y, int w, int h, int direction_deg)
{
    if (!prlp2dup_state.initialized) return;
    prlp2dup_state.zombie_id = zombie_id;
    prlp2dup_state.zombie_x = x;
    prlp2dup_state.zombie_y = y;
    prlp2dup_state.zombie_w = w;
    prlp2dup_state.zombie_h = h;
    prlp2dup_state.zombie_dir = direction_deg;
    if (zombie_id > 0) (void)prlp2d_fluidum_actor_sync(zombie_id, (unsigned long)zombie_id, 0UL, 1, 1, (long)x, (long)y, 0L);
    prlp2dup_update_vision_from_game();
}

int prlp2d_upgrade_pack_vision_detected(void)
{
    if (!prlp2dup_state.initialized) return 0;
    return prlp2dup_state.vision_query.detected > 0 ? 1 : 0;
}

int prlp2d_upgrade_pack_vision_suspicion(void)
{
    if (!prlp2dup_state.initialized) return 0;
    return gv2d_fx_to_int(prlp2dup_state.vision_memory.suspicion);
}

int prlp2d_upgrade_pack_collect_nearest(void)
{
    int rc;
    int before_active;
    int after_active;
    gkinv_u16 out_index;
    PBB_ItemEvent ev;
    if (!prlp2dup_state.initialized || prlp2dup_state.item_actor_id < 0) return 0;
    prlp2dup_update_item_actor_from_player();
    before_active = pbb_item_count_active(&prlp2dup_state.item_world);
    rc = pbb_item_interact_actor_nearest(&prlp2dup_state.item_world,
                                         prlp2dup_state.item_actor_id,
                                         PBB_FIXED_FROM_INT(28),
                                         PBB_FIXED_FROM_INT(28));
    after_active = pbb_item_count_active(&prlp2dup_state.item_world);
    while (pbb_item_event_pop(&prlp2dup_state.item_world, &ev)) {
        if (ev.type == PBB_EVENT_ITEM_TOUCHED) ++prlp2dup_state.pickup_touch_count;
        if (ev.type == PBB_EVENT_ITEM_INTERACTED || ev.type == PBB_EVENT_ITEM_CONSUMED || ev.type == PBB_EVENT_ITEM_DESTROYED) {
            prlp2dup_state.pickup_last_item_id = ev.item_id;
        }
    }
    if (rc != 0 || after_active < before_active) {
        out_index = 0u;
        (void)gkinv_add_item(&prlp2dup_state.inv_db, &prlp2dup_state.inv, 1u, 1u, &out_index);
        ++prlp2dup_state.pickup_interact_count;
        prlp2dup_state.pickup_last_added_item_id = 1;
        prlp2dup_state.pickup_last_added_qty = 1;
        prlp2dup_state.pickup_last_item_id = prlp2dup_state.item_spawn_id;
        prlp2dup_publish_runtime_flags();
        return 1;
    }
    return 0;
}


static void prlp2dup_dir_from_gm_degrees(int direction_deg, pbb2d_fp *out_x, pbb2d_fp *out_y)
{
    int d;
    d = direction_deg % 360;
    if (d < 0) d += 360;
    if (d >= 315 || d < 45) { if (out_x) *out_x = PBB2D_FP_ONE; if (out_y) *out_y = 0; return; }
    if (d >= 45 && d < 135) { if (out_x) *out_x = 0; if (out_y) *out_y = -PBB2D_FP_ONE; return; }
    if (d >= 135 && d < 225) { if (out_x) *out_x = -PBB2D_FP_ONE; if (out_y) *out_y = 0; return; }
    if (out_x) *out_x = 0;
    if (out_y) *out_y = PBB2D_FP_ONE;
}


int prlp2d_upgrade_pack_projectile_count(void)
{
    if (!prlp2dup_state.initialized) return 0;
    return pbb2d_count_active(&prlp2dup_state.projectile_core);
}

int prlp2d_upgrade_pack_projectile_view(int active_index, PRLP2DUP_ProjectileView *out_view)
{
    const PBB2D_Projectile *p;
    if (!prlp2dup_state.initialized || out_view == 0 || active_index < 0) return 0;
    p = pbb2d_get_active_const(&prlp2dup_state.projectile_core, active_index);
    if (p == 0 || !p->active) return 0;
    out_view->id = p->id;
    out_view->owner_id = p->owner_id;
    out_view->type_id = p->type_id;
    out_view->w = PBB2D_FP_TO_INT(p->w);
    out_view->h = PBB2D_FP_TO_INT(p->h);
    if (out_view->w <= 0) out_view->w = 4;
    if (out_view->h <= 0) out_view->h = 4;
    /* PBB2D stores projectile x/y as its center; the engine collision API uses AABB top-left. */
    out_view->x = PBB2D_FP_TO_INT(p->x - (p->w / 2));
    out_view->y = PBB2D_FP_TO_INT(p->y - (p->h / 2));
    out_view->damage = p->damage;
    return 1;
}

void prlp2d_upgrade_pack_release_projectile(int projectile_id)
{
    if (!prlp2dup_state.initialized || projectile_id <= 0) return;
    pbb2d_release_by_id(&prlp2dup_state.projectile_core, projectile_id, PBB2D_RELEASE_OBJECT);
    prlp2dup_publish_runtime_flags();
}

void prlp2d_upgrade_pack_set_vision_debug(int enabled)
{
    if (!prlp2dup_state.initialized) return;
    prlp2dup_state.vision_debug_enabled = enabled ? 1 : 0;
    prlp2dup_set_int("upgrade_pack.vision.debug", (long)prlp2dup_state.vision_debug_enabled);
}

int prlp2d_upgrade_pack_get_vision_debug(void)
{
    if (!prlp2dup_state.initialized) return 0;
    return prlp2dup_state.vision_debug_enabled;
}

void prlp2d_upgrade_pack_input(int pause_open, int up_press, int down_press, int left_press, int right_press, int accept_press, int cancel_press)
{
    if (!prlp2dup_state.initialized) return;
    prlp2dup_state.pause_open = pause_open ? 1 : 0;
    prlp2dup_state.in_up_press = up_press ? 1 : 0;
    prlp2dup_state.in_down_press = down_press ? 1 : 0;
    prlp2dup_state.in_left_press = left_press ? 1 : 0;
    prlp2dup_state.in_right_press = right_press ? 1 : 0;
    prlp2dup_state.in_accept_press = accept_press ? 1 : 0;
    prlp2dup_state.in_cancel_press = cancel_press ? 1 : 0;
    prlp2dup_set_int("upgrade_pack.pause.open", (long)prlp2dup_state.pause_open);
}

int prlp2d_upgrade_pack_fire_projectile(int owner_id, int type_id, int x, int y, int speed, int direction_deg, int damage, int life)
{
    PBB2D_ProjectileDef def;
    PBB2D_Projectile *p;
    pbb2d_fp dx;
    pbb2d_fp dy;
    if (!prlp2dup_state.initialized) return 0;
    if (type_id <= 0) type_id = PRLP2DUP_PROJ_SPARK;
    if (speed <= 0) speed = 6;
    if (life <= 0) life = 90;
    if (damage <= 0) damage = 1;

    pbb2d_def_clear(&def);
    def.used = 1;
    def.type_id = type_id;
    def.move_type = PBB2D_MOVE_LINEAR;
    def.on_world = PBB2D_RESPONSE_DESTROY;
    def.on_object = PBB2D_RESPONSE_DESTROY;
    def.on_life = PBB2D_RESPONSE_DESTROY;
    def.shape = PBB2D_SHAPE_AABB;
    def.flags = PBB2D_FLAG_HIT_OBJECTS;
    def.w = PBB2D_FP_FROM_INT(8);
    def.h = PBB2D_FP_FROM_INT(8);
    def.speed = PBB2D_FP_FROM_INT(speed);
    def.max_speed = PBB2D_FP_FROM_INT(speed);
    def.damage = damage;
    def.life = life;
    def.team = 1;
    (void)pbb2d_set_def(&prlp2dup_state.projectile_core, type_id, &def);

    prlp2dup_dir_from_gm_degrees(direction_deg, &dx, &dy);
    p = pbb2d_spawn_type(&prlp2dup_state.projectile_core,
                         type_id,
                         owner_id,
                         0,
                         PBB2D_FP_FROM_INT(x),
                         PBB2D_FP_FROM_INT(y),
                         dx,
                         dy);
    if (p == 0) return 0;
    prlp2dup_state.game_projectile_spawned++;
    prlp2dup_state.game_projectile_last_id = p->id;
    prlp2dup_set_int("upgrade_pack.projectiles.game_spawned", (long)prlp2dup_state.game_projectile_spawned);
    prlp2dup_set_int("upgrade_pack.projectiles.last_id", (long)prlp2dup_state.game_projectile_last_id);
    prlp2dup_set_int("upgrade_pack.projectiles.last_damage", (long)damage);
    prlp2dup_set_int("upgrade_pack.projectiles.last_life", (long)life);
    return p->id;
}

void prlp2d_upgrade_pack_tick(unsigned long frame)
{
    GS89_Input input;
    if (!prlp2dup_state.initialized) return;

    pbb2d_update(&prlp2dup_state.projectile_core);
    prlp2dup_update_item_actor_from_player();
    (void)pbb_item_touch_actor_all(&prlp2dup_state.item_world, prlp2dup_state.item_actor_id);
    prlp2dup_update_vision_from_game();
    prlp2d_fluidum_services_tick(frame);

    gmenu_begin_frame(&prlp2dup_state.menu);
    if (prlp2dup_state.pause_open) {
        if (prlp2dup_state.in_up_press) (void)gmenu_up(&prlp2dup_state.menu);
        if (prlp2dup_state.in_down_press) (void)gmenu_down(&prlp2dup_state.menu);
        if (prlp2dup_state.in_left_press) (void)gmenu_left(&prlp2dup_state.menu);
        if (prlp2dup_state.in_right_press) (void)gmenu_right(&prlp2dup_state.menu);
        if (prlp2dup_state.in_accept_press) (void)gmenu_accept(&prlp2dup_state.menu);
        if (prlp2dup_state.in_cancel_press) (void)gmenu_cancel(&prlp2dup_state.menu);
    }
    (void)gmenu_tick(&prlp2dup_state.menu, GMENU_FX_ONE);
    gmenu_end_frame(&prlp2dup_state.menu);

    gs89_input_clear(&input);
    gs89_update(&prlp2dup_state.screen, &input);

    prlp2dup_refresh_status();
    if (prlp2dup_state.status_label_id > 0) (void)gs89_widget_set_text(&prlp2dup_state.screen, prlp2dup_state.status_label_id, prlp2dup_state.status);
    if (prlp2dup_state.bar_id > 0) (void)gs89_bar_set_value(&prlp2dup_state.screen, prlp2dup_state.bar_id, prlp2dup_state.ready_count);
    gs89_layout(&prlp2dup_state.screen);
    prlp2dup_publish_runtime_flags();
}

static void prlp2dup_gs_draw_rect(void *user, int x, int y, int w, int h, GS89_Color color)
{
    const PRLP2DUP_DrawApi *api;
    api = (const PRLP2DUP_DrawApi *)user;
    if (api != 0 && api->draw_rect != 0) api->draw_rect(api->user, x, y, w, h, (unsigned long)color);
}

static void prlp2dup_gs_draw_frame(void *user, int x, int y, int w, int h, GS89_Color color)
{
    const PRLP2DUP_DrawApi *api;
    api = (const PRLP2DUP_DrawApi *)user;
    if (api != 0 && api->draw_frame != 0) api->draw_frame(api->user, x, y, w, h, (unsigned long)color);
}

static void prlp2dup_gs_draw_text(void *user, int x, int y, const char *text, GS89_Color color)
{
    const PRLP2DUP_DrawApi *api;
    api = (const PRLP2DUP_DrawApi *)user;
    if (api != 0 && api->draw_text != 0) api->draw_text(api->user, x, y, text, (unsigned long)color);
}

static void prlp2dup_gs_draw_image(void *user, int image_id, int x, int y, int w, int h)
{
    (void)user;
    (void)image_id;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
}

static void prlp2dup_gs_clip_begin(void *user, int x, int y, int w, int h)
{
    (void)user;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
}

static void prlp2dup_gs_clip_end(void *user)
{
    (void)user;
}


static void prlp2dup_draw_line_fallback(const PRLP2DUP_DrawApi *draw, int x1, int y1, int x2, int y2, unsigned long rgb)
{
    int dx;
    int dy;
    int sx;
    int sy;
    int err;
    int e2;
    int i;
    if (draw == 0) return;
    if (draw->draw_line != 0) { draw->draw_line(draw->user, x1, y1, x2, y2, rgb); return; }
    if (draw->draw_rect == 0) return;
    dx = x2 > x1 ? x2 - x1 : x1 - x2;
    dy = y2 > y1 ? y2 - y1 : y1 - y2;
    sx = x1 < x2 ? 1 : -1;
    sy = y1 < y2 ? 1 : -1;
    err = dx - dy;
    for (i = 0; i < 512; ++i) {
        draw->draw_rect(draw->user, x1, y1, 2, 2, rgb);
        if (x1 == x2 && y1 == y2) break;
        e2 = err * 2;
        if (e2 > -dy) { err -= dy; x1 += sx; }
        if (e2 < dx) { err += dx; y1 += sy; }
    }
}

static void prlp2dup_render_items(const PRLP2DUP_DrawApi *draw)
{
    PBB_ItemIter it;
    PBB_Item *item;
    int x;
    int y;
    int w;
    int h;
    if (draw == 0) return;
    pbb_item_iter_visible_begin(&it);
    while (pbb_item_iter_next(&prlp2dup_state.item_world, &it, &item)) {
        if (item == 0) continue;
        x = PBB_FIXED_TO_INT(item->x - item->half_w);
        y = PBB_FIXED_TO_INT(item->y - item->half_h);
        w = PBB_FIXED_TO_INT(item->half_w * 2);
        h = PBB_FIXED_TO_INT(item->half_h * 2);
        if (w <= 0) w = 8;
        if (h <= 0) h = 8;
        if (draw->draw_rect != 0) draw->draw_rect(draw->user, x, y, w, h, 0xFFE36AUL);
        if (draw->draw_frame != 0) draw->draw_frame(draw->user, x - 2, y - 2, w + 4, h + 4, 0x77FFAAUL);
        if (draw->draw_text != 0) draw->draw_text(draw->user, x - 8, y - 12, "E", 0xF8F0FFUL);
    }
}

static void prlp2dup_render_vision_debug(const PRLP2DUP_DrawApi *draw)
{
    int ox;
    int oy;
    int fx;
    int fy;
    int core_x;
    int core_y;
    int peri_x;
    int peri_y;
    int px;
    int py;
    unsigned long col;
    if (draw == 0) return;
    ox = gv2d_fx_to_int(prlp2dup_state.vision_sensor.origin.x);
    oy = gv2d_fx_to_int(prlp2dup_state.vision_sensor.origin.y);
    fx = gv2d_fx_to_int(prlp2dup_state.vision_sensor.forward.x);
    fy = gv2d_fx_to_int(prlp2dup_state.vision_sensor.forward.y);
    core_x = ox + fx * gv2d_fx_to_int(prlp2dup_state.vision_sensor.range);
    core_y = oy + fy * gv2d_fx_to_int(prlp2dup_state.vision_sensor.range);
    peri_x = ox + fx * gv2d_fx_to_int(prlp2dup_state.vision_sensor.peripheral_range);
    peri_y = oy + fy * gv2d_fx_to_int(prlp2dup_state.vision_sensor.peripheral_range);
    px = gv2d_fx_to_int(prlp2dup_state.vision_targets[0].center.x);
    py = gv2d_fx_to_int(prlp2dup_state.vision_targets[0].center.y);
    col = prlp2dup_state.vision_query.detected ? 0xFF4A4AUL : 0x44AAFFUL;
    if (draw->draw_frame != 0) {
        draw->draw_frame(draw->user, ox - 96, oy - 96, 192, 192, 0x30364DUL);
        draw->draw_frame(draw->user, ox - 48, oy - 48, 96, 96, 0x262B44UL);
    }
    prlp2dup_draw_line_fallback(draw, ox, oy, core_x, core_y, col);
    prlp2dup_draw_line_fallback(draw, ox, oy, peri_x, peri_y, 0xFF7AD9UL);
    prlp2dup_draw_line_fallback(draw, ox, oy, px, py, prlp2dup_state.vision_query.detected ? 0x77FFAAUL : 0x777777UL);
    if (draw->draw_rect != 0) {
        draw->draw_rect(draw->user, ox - 3, oy - 3, 6, 6, 0xFF4A4AUL);
        draw->draw_rect(draw->user, px - 3, py - 3, 6, 6, 0x44AAFFUL);
    }
    if (draw->draw_text != 0) draw->draw_text(draw->user, ox - 40, oy - 112, prlp2dup_state.vision_query.detected ? "ZOMBIE SEES PLAYER" : "VISION: BLIND/BACK", col);
}

static void prlp2dup_render_projectiles(const PRLP2DUP_DrawApi *draw)
{
    PBB2D_DrawItem items[32];
    int count;
    int i;
    count = pbb2d_collect_draw_items(&prlp2dup_state.projectile_core, items, 32, -1, -1);
    for (i = 0; i < count; ++i) {
        int x;
        int y;
        int w;
        int h;
        w = PBB2D_FP_TO_INT(items[i].w);
        h = PBB2D_FP_TO_INT(items[i].h);
        if (w <= 0) w = 4;
        if (h <= 0) h = 4;
        x = PBB2D_FP_TO_INT(items[i].x - (items[i].w / 2));
        y = PBB2D_FP_TO_INT(items[i].y - (items[i].h / 2));
        if (draw->draw_rect != 0) draw->draw_rect(draw->user, x, y, w, h, 0x77FFAAUL);
        if (draw->draw_frame != 0) draw->draw_frame(draw->user, x - 1, y - 1, w + 2, h + 2, 0xFF7AD9UL);
    }
}

static void prlp2dup_render_menu(const PRLP2DUP_DrawApi *draw)
{
    GMENU_DrawItem items[32];
    int count;
    int i;
    int x;
    int y;
    int w;
    int h;
    char line[96];
    if (draw->draw_rect != 0) draw->draw_rect(draw->user, 14, 14, 280, 158, 0x10121AUL);
    if (draw->draw_frame != 0) draw->draw_frame(draw->user, 14, 14, 280, 158, 0xFF7AD9UL);
    if (draw->draw_text != 0) draw->draw_text(draw->user, 24, 24, "PAUSE / GMENU89 + LUMI", 0xF8F0FFUL);
    if (draw->draw_text != 0) draw->draw_text(draw->user, 24, 40, "Enter/Esc: resume  |  Arrows: move", 0xB7B7D9UL);
    count = gmenu_build_draw_list_for_menu(&prlp2dup_state.menu, prlp2dup_state.menu_id, items, 32);
    for (i = 0; i < count; ++i) {
        x = 24 + gmenu_fx_to_int(items[i].rect.x);
        y = 52 + gmenu_fx_to_int(items[i].rect.y);
        w = gmenu_fx_to_int(items[i].rect.w);
        h = gmenu_fx_to_int(items[i].rect.h);
        if (w <= 0) w = 180;
        if (h <= 0) h = 14;
        if ((items[i].state & GMENU_DRAW_SELECTED) != 0L) {
            if (draw->draw_rect != 0) draw->draw_rect(draw->user, x - 2, y - 1, w + 4, h + 2, 0x262B44UL);
            if (draw->draw_frame != 0) draw->draw_frame(draw->user, x - 2, y - 1, w + 4, h + 2, 0x77FFAAUL);
        }
        if (draw->draw_text != 0) draw->draw_text(draw->user, x, y + 3, items[i].text, 0xF8F0FFUL);
        if ((items[i].flags & GMENU_DRAW_HAS_VALUE) != 0L && draw->draw_text != 0) draw->draw_text(draw->user, x + 118, y + 3, items[i].value_text, 0x77FFAAUL);
    }
    PRLP2DUP_SNPRINTF(line, sizeof(line), "INV medkits=%u | items=%d | pbb active=%d",
                  (unsigned int)gkinv_count_item(&prlp2dup_state.inv, 1u),
                  pbb_item_count_active(&prlp2dup_state.item_world),
                  pbb2d_count_active(&prlp2dup_state.projectile_core));
    line[sizeof(line) - 1UL] = '\0';
    if (draw->draw_text != 0) draw->draw_text(draw->user, 24, 148, line, 0x77FFAAUL);
}


void prlp2d_upgrade_pack_render_hud_bars(const PRLP2DUP_DrawApi *draw, int hp, int max_hp, int weapon_energy, int pickups)
{
    GBar89_RenderOps ops;
    GBar89_Meter hp_bar;
    GBar89_Meter weapon_bar;
    char label[64];
    long hp_value;
    long weapon_value;
    if (draw == 0 || prlp2dup_state.ok_gbar == 0) return;
    memset(&ops, 0, sizeof(ops));
    ops.user = (void *)draw;
    ops.draw_rect = prlp2dup_gbar_draw_rect;
    ops.draw_line = prlp2dup_gbar_draw_line;
    ops.draw_text = prlp2dup_gbar_draw_text;
    hp_value = 0;
    if (max_hp > 0) hp_value = ((long)hp * 100L) / (long)max_hp;
    if (hp_value < 0L) hp_value = 0L;
    if (hp_value > 100L) hp_value = 100L;
    gbar89_init(&hp_bar);
    gbar89_apply_theme(&hp_bar, GBAR89_THEME_HEALTH);
    gbar89_set_rect(&hp_bar, 12, 330, 132, 14);
    gbar89_set_range(&hp_bar, 0, 100);
    gbar89_set_value(&hp_bar, hp_value);
    hp_bar.visual_value = hp_value;
    hp_bar.lag_value = hp_value;
    hp_bar.flags |= GBAR89_FLAG_DRAW_MARKERS | GBAR89_FLAG_DRAW_PATTERN | GBAR89_FLAG_AUTO_STATE | GBAR89_FLAG_DRAW_LABEL;
    hp_bar.style.border_size = 1;
    hp_bar.style.padding_left = 2;
    hp_bar.style.padding_top = 2;
    hp_bar.style.padding_right = 2;
    hp_bar.style.padding_bottom = 2;
    gbar89_set_pattern(&hp_bar, GBAR89_PATTERN_TICKS, 12, 1);
    gbar89_set_label_mode(&hp_bar, GBAR89_LABEL_CUSTOM);
    PRLP2DUP_SNPRINTF(label, sizeof(label), "BVH HP %d/%d", hp, max_hp);
    gbar89_set_label_text(&hp_bar, label);
    gbar89_tick(&hp_bar, 16);
    gbar89_draw(&hp_bar, &ops);

    weapon_value = (long)((weapon_energy * 7 + pickups * 13) % 101);
    gbar89_init(&weapon_bar);
    gbar89_apply_theme(&weapon_bar, GBAR89_THEME_PROGRESS);
    gbar89_set_rect(&weapon_bar, 12, 312, 132, 10);
    gbar89_set_range(&weapon_bar, 0, 100);
    gbar89_set_value(&weapon_bar, weapon_value);
    weapon_bar.visual_value = weapon_value;
    weapon_bar.flags |= GBAR89_FLAG_DRAW_PATTERN | GBAR89_FLAG_DRAW_LABEL;
    weapon_bar.style.border_size = 1;
    weapon_bar.style.padding_left = 1;
    weapon_bar.style.padding_top = 1;
    weapon_bar.style.padding_right = 1;
    weapon_bar.style.padding_bottom = 1;
    gbar89_set_pattern(&weapon_bar, GBAR89_PATTERN_VERTICAL_STRIPES, 10, 1);
    gbar89_set_label_mode(&weapon_bar, GBAR89_LABEL_CUSTOM);
    gbar89_set_label_text(&weapon_bar, "BVH WEAPON");
    gbar89_tick(&weapon_bar, 16);
    gbar89_draw(&weapon_bar, &ops);
}

void prlp2d_upgrade_pack_render_menu_overlay(const PRLP2DUP_DrawApi *draw)
{
    if (draw == 0 || prlp2dup_state.ok_gmenu == 0) return;
    prlp2dup_render_menu(draw);
}

void prlp2d_upgrade_pack_render(const PRLP2DUP_DrawApi *draw)
{
    GS89_Renderer renderer;
    if (!prlp2dup_state.initialized || draw == 0) return;
    memset(&renderer, 0, sizeof(renderer));
    renderer.user = (void *)draw;
    renderer.draw_rect = prlp2dup_gs_draw_rect;
    renderer.draw_frame = prlp2dup_gs_draw_frame;
    renderer.draw_text = prlp2dup_gs_draw_text;
    renderer.draw_image = prlp2dup_gs_draw_image;
    renderer.clip_begin = prlp2dup_gs_clip_begin;
    renderer.clip_end = prlp2dup_gs_clip_end;
    gs89_render(&prlp2dup_state.screen, &renderer);
    prlp2dup_render_items(draw);
    prlp2dup_render_projectiles(draw);
    if (prlp2dup_state.vision_debug_enabled) prlp2dup_render_vision_debug(draw);
    if (prlp2dup_state.pause_open) prlp2dup_render_menu(draw);
}


int prlp2d_upgrade_pack_gatecore_ready(void)
{
    return prlp2dup_state.ok_gatecore;
}

const char *prlp2d_upgrade_pack_gatecore_message(void)
{
    return prlp2dup_state.gate_result.message;
}

const char *prlp2d_upgrade_pack_gatecore_pending_room(void)
{
    return prlp2dup_state.gate_result.pending_room;
}

void prlp2d_upgrade_pack_shutdown(void)
{
    if (!prlp2dup_state.initialized) return;
    prlp2dup_log("G2 upgrade pack bridge shutdown");
    prlp2d_fluidum_services_shutdown();
    prlp2dup_state.initialized = 0;
}

int prlp2d_upgrade_pack_ready(void)
{
    return prlp2dup_state.ready;
}

int prlp2d_upgrade_pack_ready_count(void)
{
    return prlp2dup_state.ready_count;
}

const char *prlp2d_upgrade_pack_status(void)
{
    return prlp2dup_state.status;
}
