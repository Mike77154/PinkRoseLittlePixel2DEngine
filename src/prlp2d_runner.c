/*
   PinkRoseLittlePixel2DEngine v6.45 FONT RUNTIME BVH+GBAR LUMI+GMENU UI runner.
   Goal: no genre-specific MMX/topdown guards. Game behavior is authored by scripts.
   The runner exposes generic verbs: entities, solids, input, physics opt-in,
   collisions, projectiles, pickups, camera, HUD, and profiler.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <math.h>
#include "gx2d_transform.h"
#include "API/ddsl_api.h"
#include "fpi.h"
#include "rpyl.h"
#include "gk89.h"
#include "gkinv.h"
#include "graph_femme_text_overlay.h"
#include "prlp2d_upgrade_pack_bridge.h"
#include "prlp2d_fluidum_services.h"
#include "prlp2d_sprite_stack_services.h"
#include "prlp2d_primitive_stack89.h"
#include "prlp2d_display_stack89.h"
#include "prlp2d_howlund_window89.h"
#include "prlp2d_present_switch89.h"
#include "prlp2d_camera_follow89.h"
#include "prlp2d_audio_stack89.h"
#include "prlp2d_text_stack89.h"
#include "graphicscale89.h"
#include "input_keys89.h"
#include "input_hook.h"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include "input_hook_backend_win32_async.h"
#include "howm89_win32_backend.h"
#endif

#define PRLP2D_W 640
#define PRLP2D_H 360
#define PRLP2D_MAX_ENT 256
#define PRLP2D_MAX_OBJ 64
#define PRLP2D_MAX_SOLID 128
#define PRLP2D_MAX_FPI_RULES 128
#define PRLP2D_MAX_TOK 16
#define PRLP2D_PATH 256
#define PRLP2D_NAME 64
#define PRLP2D_KEY_COUNT 256
#define PRLP2D_PROFILE_COUNT 12
#define PRLP2D_MAX_DDSL_RULES 192
#define PRLP2D_DDSL_OFFICIAL_SOURCE_CAP 24576
#define PRLP2D_DDSL_ARENA_BYTES 98304
#define PRLP2D_MAX_DDSL_CONDS 4
#define PRLP2D_MAX_ACTION_ALIAS 32
#define PRLP2D_LIBS 92

#define PRLP2D_KIND_NONE 0
#define PRLP2D_KIND_ACTOR 1
#define PRLP2D_KIND_SOLID 2
#define PRLP2D_KIND_PROJECTILE 3
#define PRLP2D_KIND_PICKUP 4
#define PRLP2D_KIND_ENEMY 5
#define PRLP2D_KIND_VISUAL 6

#define PRLP2D_ATTACH_NONE 0
#define PRLP2D_ATTACH_BOTTOM_CENTER 1
#define PRLP2D_ATTACH_FEET 2

#define PRLP2D_VISUAL_WITHOUTSPRITE 0
#define PRLP2D_VISUAL_WITHSPRITE 1

#define PRLP2D_INPUT_DEFAULT 0
#define PRLP2D_INPUT_BUSTER_AUDIT 1

#define PRLP2D_PICK_NONE 0
#define PRLP2D_PICK_HEAL 1
#define PRLP2D_PICK_WEAPON 2
#define PRLP2D_PICK_HEART 3

#define PRLP2D_KEY_LEFT 0x50
#define PRLP2D_KEY_RIGHT 0x4F
#define PRLP2D_KEY_SPACE 0x2C
#define PRLP2D_KEY_SHIFT 0xE1
#define PRLP2D_KEY_F 0x09
#define PRLP2D_KEY_Q 0x14
#define PRLP2D_KEY_TAB 0x2B
#define PRLP2D_KEY_UP 0x52

#define PRLP2D_PROF_INPUT 0
#define PRLP2D_PROF_SCRIPT 1
#define PRLP2D_PROF_AI 2
#define PRLP2D_PROF_PHYS 3
#define PRLP2D_PROF_COLLISION 4
#define PRLP2D_PROF_PROJECTILES 5
#define PRLP2D_PROF_PICKUPS 6
#define PRLP2D_PROF_CAMERA 7
#define PRLP2D_PROF_RENDER 8
#define PRLP2D_PROF_BVH_GBAR 9
#define PRLP2D_PROF_LUMI_GMENU 10
#define PRLP2D_PROF_COUNT 11

#ifndef CLOCKS_PER_SEC
#define CLOCKS_PER_SEC 1000000
#endif

#if defined(_MSC_VER)
#define PRLP2D_SNPRINTF _snprintf
#else
#define PRLP2D_SNPRINTF snprintf
#endif

#if !defined(_MSC_VER)
# if !defined(__STDC_VERSION__) || (__STDC_VERSION__ < 199901L)
int snprintf(char *str, size_t size, const char *format, ...);
# endif
#endif

typedef struct PRLP2DInput {
    int key[PRLP2D_KEY_COUNT];
    int prev[PRLP2D_KEY_COUNT];
} PRLP2DInput;

typedef struct PRLP2DObjectDef {
    int used;
    char name[PRLP2D_NAME];
    char kind_name[PRLP2D_NAME];
    char sprite[PRLP2D_PATH];
    char script[PRLP2D_PATH];
    char visual_child[PRLP2D_NAME];
    int sprite_tile;
    int attach_anchor;
    int inherit_facing;
    int draw_body;
    GS89_Spec graphic_scale;
    int kind;
    float x;
    float y;
    float w;
    float h;
    int hp;
    int max_hp;
    int solid;
    int control;
    int pickup_type;
    int pickup_amount;
} PRLP2DObjectDef;

typedef struct PRLP2DProfile {
    int used;
    char name[PRLP2D_NAME];
    int use_gravity;
    int use_friction_ground;
    int use_friction_air;
    int use_wall_slide;
    int use_wall_jump;
    int use_dash;
    int use_smoothing;
    float gravity;
    float accel_ground;
    float accel_air;
    float max_run;
    float friction_ground;
    float friction_air;
    float jump_speed;
    float max_fall;
    float wall_slide_speed;
    float wall_jump_x;
    float wall_jump_y;
    float dash_speed;
    int dash_frames;
    float shoot_speed;
    int shoot_cooldown;
    int projectile_lifetime;
    int projectile_damage;
    int buster_medium_frames;
    int buster_big_frames;
    float buster_small_w;
    float buster_small_h;
    float buster_medium_w;
    float buster_medium_h;
    float buster_big_w;
    float buster_big_h;
    float kill_l;
    float kill_t;
    float kill_r;
    float kill_b;
} PRLP2DProfile;

typedef struct PRLP2DEntity {
    int active;
    int id;
    char name[PRLP2D_NAME];
    char sprite[PRLP2D_PATH];
    sa89_id sprite_asset;
    sa89_id sprite_player;
    int sprite_tile;
    int kind;
    int parent_id;
    int attach_anchor;
    int inherit_facing;
    int draw_body;
    GS89_Spec graphic_scale;
    float x;
    float y;
    float vx;
    float vy;
    float w;
    float h;
    int hp;
    int max_hp;
    int solid;
    int control;
    int facing;
    int on_ground;
    int wall_left;
    int wall_right;
    int is_wallsliding;
    int sensor_frame;
    int dash_left;
    int shoot_cd;
    int buster_charge_frames;
    int projectile_type;
    int age;
    int lifetime;
    int damage;
    int owner;
    int pickup_type;
    int pickup_amount;
    gx2_transform2d transform;
    int fpi_state;
    int fpi_timer;
    int script_index;
} PRLP2DEntity;

typedef struct PRLP2DFpiRule {
    int used;
    char conds[8][PRLP2D_NAME];
    int cond_count;
    char acts[8][PRLP2D_NAME];
    int act_count;
} PRLP2DFpiRule;

typedef struct PRLP2DFpiIds {
    int cond_state;
    int cond_timergreater;
    int cond_healthless;
    int cond_wallright;
    int cond_wallleft;
    int cond_plrdistwithin;
    int act_timerstart;
    int act_state;
    int act_faceleft;
    int act_faceright;
    int act_rotatetoplr;
    int act_movefore;
    int act_shootplr;
    int act_destroy;
} PRLP2DFpiIds;


typedef struct PRLP2DDdslCond {
    char op[PRLP2D_NAME];
    char arg[PRLP2D_NAME];
    char arg2[PRLP2D_NAME];
} PRLP2DDdslCond;

typedef struct PRLP2DDdslRule {
    int used;
    PRLP2DDdslCond cond[PRLP2D_MAX_DDSL_CONDS];
    int cond_count;
    char action[PRLP2D_NAME];
    char arg1[PRLP2D_NAME];
    char arg2[PRLP2D_NAME];
    char official_source[384];
    ddsl_program *official_ast;
} PRLP2DDdslRule;

typedef union PRLP2DDdslArenaStorage {
    void *align_pointer;
    long align_long;
    unsigned char bytes[PRLP2D_DDSL_ARENA_BYTES];
} PRLP2DDdslArenaStorage;

typedef struct PRLP2DActionAlias {
    int used;
    char name[PRLP2D_NAME];
    int key;
} PRLP2DActionAlias;

typedef struct PRLP2DWorld {
    char root[PRLP2D_PATH];
    PRLP2DObjectDef defs[PRLP2D_MAX_OBJ];
    int def_count;
    PRLP2DEntity ent[PRLP2D_MAX_ENT];
    int next_id;
    int active_actor;
    PRLP2DProfile actor_profile;
    PRLP2DProfile projectile_profile;
    PRLP2DFpiRule fpi[PRLP2D_MAX_FPI_RULES];
    int fpi_count;
    PRLP2DDdslRule ddsl[PRLP2D_MAX_DDSL_RULES];
    int ddsl_count;
    char ddsl_official_source[PRLP2D_DDSL_OFFICIAL_SOURCE_CAP];
    int ddsl_official_len;
    int ddsl_official_ready;
    PRLP2DDdslArenaStorage ddsl_arena_mem;
    ddsl_arena ddsl_arena_obj;
    ddsl_store ddsl_store_obj;
    ddsl_runtime ddsl_runtime_obj;
    ddsl_program_bundle ddsl_bundle;
    ddsl_program *ddsl_ast;
    PRLP2DEntity *ddsl_emit_entity;
    int ddsl_emit_count;
    FPI_Context *fpi_ctx;
    PRLP2DFpiIds fpi_ids;
    int fpi_official_ready;
    int fpi_official_ticks;
    RpylContext *rpyl_ctx;
    int rpyl_official_ready;
    int gkin_official_queries;
    int gkin_fallback_queries;
    int gx2d_action_writes;
    PRLP2DActionAlias alias[PRLP2D_MAX_ACTION_ALIAS];
    int alias_count;
    PRLP2DInput input;
#if defined(_WIN32)
    input_hook input_hook_ctx;
    ihk_win32_async_backend input_hook_backend_state;
    ihk_backend input_hook_backend_iface;
#endif
    float cam_x;
    float cam_y;
    PRLP2DDisplayStack89 display;
    PRLP2DPresent89 presentation;
    PRLP2DCameraFollow89 camera_follow;
    int sprite_clip_active;
    int sprite_clip_x;
    int sprite_clip_y;
    int sprite_clip_w;
    int sprite_clip_h;
    int debug_hitboxes;
    int visual_mode;
    int visual_overlay;
    int visual_hot_reload;
    unsigned int visual_reload_checks;
    int scripted_input_mode;
    GS89_Spec sprite_draw_scale;
    unsigned int buster_spawned[4];
    unsigned int sprite_tile_draws;
    unsigned int visual_anchor_draws;
    int visual_anchor_error_last;
    unsigned int *fb;
    double prof[PRLP2D_PROF_COUNT];
    int frames;
    int projectiles_spawned;
    int projectile_hits;
    int pickups_taken;
    TextOverlayRuntime overlay_rt;
    TextOverlayConfig overlay_cfg;
    TextOverlayBackend overlay_backend;
    char overlay_text[256];
    int overlay_ready;
    PRLP2DUP_DrawApi ui_draw_api;
    int ui_ready;
    int ui_menu_open;
} PRLP2DWorld;

static unsigned int prlp2d_ui_color(unsigned long c);
static void prlp2d_ui_draw_rect(void *user, int x, int y, int ww, int hh, unsigned long rgb);
static void prlp2d_ui_draw_frame(void *user, int x, int y, int ww, int hh, unsigned long rgb);
static void prlp2d_ui_draw_line(void *user, int x1, int y1, int x2, int y2, unsigned long rgb);
static void prlp2d_ui_draw_text(void *user, int x, int y, const char *text, unsigned long rgb);
static int prlp2d_text_blit_alpha(void *user, const unsigned char *mask, int mask_w, int mask_h, int mask_stride, int dst_x, int dst_y, unsigned long argb);
static int prlp2d_text_fill_rect(void *user, int x, int y, int ww, int hh, unsigned long argb);
static void prlp2d_host_log(void *user, const char *text);
static void prlp2d_host_set_int(void *user, const char *key, long value);
static void prlp2d_host_set_str(void *user, const char *key, const char *value);
static void prlp2d_input_poll_live(PRLP2DWorld *w);
static void prlp2d_world_shutdown(PRLP2DWorld *w);
static int prlp2d_sprite_render_draw(void *user, const SA89_ImageView *view,
                                 sa89_s32 src_x, sa89_s32 src_y,
                                 sa89_s32 src_w, sa89_s32 src_h,
                                 sa89_s32 dst_x, sa89_s32 dst_y,
                                 sa89_u32 flags);
static int prlp2d_visual_debug_load_config(PRLP2DWorld *w);
static void prlp2d_visual_debug_poll(PRLP2DWorld *w);
static PRLP2DEntity *prlp2d_visual_target(PRLP2DWorld *w, PRLP2DEntity *e);
static void prlp2d_entity_release_sprite(PRLP2DEntity *e);
static void prlp2d_entity_deactivate(PRLP2DWorld *w, PRLP2DEntity *e);
static int prlp2d_video_provider_apply(void *user, const gvc89_config *config,
                                  const gvc89_rect *presentation,
                                  int output_width, int output_height);
static int prlp2d_gameplay_provider_apply(void *user, const gpss89_config *config);
static int prlp2d_render_width(const PRLP2DWorld *w);
static int prlp2d_render_height(const PRLP2DWorld *w);
static int prlp2d_world_screen_x(const PRLP2DWorld *w, float x);
static int prlp2d_world_screen_y(const PRLP2DWorld *w, float y);
static int prlp2d_world_screen_w(const PRLP2DWorld *w, float v);
static int prlp2d_world_screen_h(const PRLP2DWorld *w, float v);

typedef struct PRLP2DBenchRow {
    char name[80];
    double sec;
    double ms_frame;
    long rss_kb;
    int ok;
} PRLP2DBenchRow;

static double prlp2d_now(void) {
#if defined(_WIN32)
    static LARGE_INTEGER freq;
    static int freq_ready = 0;
    LARGE_INTEGER now;
    if (!freq_ready) {
        QueryPerformanceFrequency(&freq);
        freq_ready = 1;
    }
    QueryPerformanceCounter(&now);
    return (double)now.QuadPart / (double)freq.QuadPart;
#else
    return (double)clock() / (double)CLOCKS_PER_SEC;
#endif
}

static long prlp2d_rss_kb(void) {
    FILE *f;
    long pages;
    long dummy;
    long kb;
    pages = 0;
    dummy = 0;
    kb = 0;
#if !defined(_WIN32)
    f = fopen("/proc/self/statm", "r");
    if (f != NULL) {
        if (fscanf(f, "%ld %ld", &dummy, &pages) == 2) {
            kb = pages * 4;
        }
        fclose(f);
    }
#else
    kb = 0;
#endif
    return kb;
}

static void prlp2d_strlcpy(char *dst, const char *src, int n) {
    int i;
    if (n <= 0) return;
    i = 0;
    while (src[i] != '\0' && i < n - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void prlp2d_trim(char *s) {
    int i;
    int j;
    int len;
    len = (int)strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r' || isspace((unsigned char)s[len - 1]))) {
        s[len - 1] = '\0';
        len--;
    }
    i = 0;
    while (s[i] != '\0' && isspace((unsigned char)s[i])) i++;
    if (i > 0) {
        j = 0;
        while (s[i] != '\0') {
            s[j++] = s[i++];
        }
        s[j] = '\0';
    }
}

static int prlp2d_split(char *line, char tok[PRLP2D_MAX_TOK][PRLP2D_NAME]) {
    int n;
    char *p;
    n = 0;
    p = strtok(line, " \t");
    while (p != NULL && n < PRLP2D_MAX_TOK) {
        prlp2d_strlcpy(tok[n], p, PRLP2D_NAME);
        n++;
        p = strtok(NULL, " \t");
    }
    return n;
}

static int prlp2d_ieq(const char *a, const char *b)
{
    unsigned char ca;
    unsigned char cb;
    if (!a || !b) return 0;
    while (*a && *b) {
        ca = (unsigned char)tolower((unsigned char)*a++);
        cb = (unsigned char)tolower((unsigned char)*b++);
        if (ca != cb) return 0;
    }
    return *a == '\0' && *b == '\0';
}

static const char *prlp2d_visual_mode_name(int mode)
{
    return mode == PRLP2D_VISUAL_WITHOUTSPRITE ? "withoutsprite" : "withsprite";
}

static int prlp2d_visual_debug_load_config(PRLP2DWorld *w)
{
    char path[PRLP2D_PATH];
    char text[4096];
    char section[32];
    char *line;
    FILE *f;
    size_t got;
    int changed;
    if (!w) return 0;
    PRLP2D_SNPRINTF(path, PRLP2D_PATH, "%s/config/GeneralConfig.cfg", w->root);
    f = fopen(path, "rb");
    if (!f) return 0;
    got = fread(text, 1U, sizeof(text) - 1U, f);
    text[got] = '\0';
    fclose(f);
    section[0] = '\0';
    changed = 0;
    line = strtok(text, "\r\n");
    while (line) {
        char *eq;
        prlp2d_trim(line);
        if (line[0] == '\0' || line[0] == ';' || line[0] == '#') { line = strtok(NULL, "\r\n"); continue; }
        if (line[0] == '[') {
            char *r;
            r = strchr(line, ']');
            if (r) { *r = '\0'; prlp2d_strlcpy(section, line + 1, (int)sizeof(section)); }
            line = strtok(NULL, "\r\n");
            continue;
        }
        if (!prlp2d_ieq(section, "Debug") && !prlp2d_ieq(section, "Visual")) { line = strtok(NULL, "\r\n"); continue; }
        eq = strchr(line, '=');
        if (eq) {
            char *key;
            char *value;
            *eq = '\0';
            key = line; value = eq + 1;
            prlp2d_trim(key); prlp2d_trim(value);
            if (prlp2d_ieq(key, "VisualMode") || prlp2d_ieq(key, "SpriteView") || prlp2d_ieq(key, "SpriteMode")) {
                if (prlp2d_ieq(value, "withoutsprite")) w->visual_mode = PRLP2D_VISUAL_WITHOUTSPRITE;
                else if (prlp2d_ieq(value, "withsprite")) w->visual_mode = PRLP2D_VISUAL_WITHSPRITE;
                changed = 1;
            } else if (prlp2d_ieq(key, "VisualOverlay") || prlp2d_ieq(key, "ColliderOverlay")) {
                w->visual_overlay = atoi(value) != 0;
                changed = 1;
            } else if (prlp2d_ieq(key, "VisualHotReload")) {
                w->visual_hot_reload = atoi(value) != 0;
                changed = 1;
            }
        }
        line = strtok(NULL, "\r\n");
    }
    return changed;
}

static void prlp2d_visual_debug_poll(PRLP2DWorld *w)
{
    if (!w || !w->visual_hot_reload) return;
    if ((w->frames % 30) != 0) return;
    w->visual_reload_checks++;
    (void)prlp2d_visual_debug_load_config(w);
}

static int prlp2d_key_down(PRLP2DInput *in, int k) {
    if (k < 0 || k >= PRLP2D_KEY_COUNT) return 0;
    return in->key[k] != 0;
}

static int prlp2d_key_press(PRLP2DInput *in, int k) {
    if (k < 0 || k >= PRLP2D_KEY_COUNT) return 0;
    return in->key[k] != 0 && in->prev[k] == 0;
}

static int prlp2d_key_release(PRLP2DInput *in, int k) {
    if (k < 0 || k >= PRLP2D_KEY_COUNT) return 0;
    return in->key[k] == 0 && in->prev[k] != 0;
}

static void prlp2d_input_next_frame(PRLP2DInput *in) {
    int i;
    for (i = 0; i < PRLP2D_KEY_COUNT; i++) in->prev[i] = in->key[i];
}

static void prlp2d_input_clear(PRLP2DInput *in) {
    int i;
    for (i = 0; i < PRLP2D_KEY_COUNT; i++) in->key[i] = 0;
}

static void prlp2d_input_scripted(PRLP2DWorld *w, int frame) {
    PRLP2DInput *in;
    if (!w) return;
    in = &w->input;
    prlp2d_input_clear(in);
    if (w->scripted_input_mode == PRLP2D_INPUT_BUSTER_AUDIT) {
        if ((frame >= 5 && frame < 105) || (frame >= 130 && frame < 280)) in->key[PRLP2D_KEY_F] = 1;
        return;
    }
    if (frame >= 0 && frame < 95) in->key[PRLP2D_KEY_RIGHT] = 1;
    if (frame == 18 || frame == 150) in->key[PRLP2D_KEY_SPACE] = 1;
    if (frame >= 35 && frame < 45) in->key[PRLP2D_KEY_SHIFT] = 1;
    if (frame == 10 || frame == 55 || frame == 75 || frame == 180) in->key[PRLP2D_KEY_F] = 1;
    if (frame == 110) in->key[PRLP2D_KEY_TAB] = 1;
    if (frame >= 120 && frame < 210) in->key[PRLP2D_KEY_RIGHT] = 1;
    if (frame == 165) in->key[PRLP2D_KEY_SPACE] = 1;
}

static void prlp2d_profile_defaults(PRLP2DProfile *p, const char *name) {
    memset(p, 0, sizeof(*p));
    p->used = 1;
    prlp2d_strlcpy(p->name, name, PRLP2D_NAME);
    p->gravity = 0.42f;
    p->accel_ground = 0.62f;
    p->accel_air = 0.34f;
    p->max_run = 3.6f;
    p->friction_ground = 0.64f;
    p->friction_air = 0.02f;
    p->jump_speed = -7.8f;
    p->max_fall = 7.2f;
    p->wall_slide_speed = 1.6f;
    p->wall_jump_x = 4.1f;
    p->wall_jump_y = -7.5f;
    p->dash_speed = 5.8f;
    p->dash_frames = 10;
    p->shoot_speed = 7.5f;
    p->shoot_cooldown = 9;
    p->projectile_lifetime = 70;
    p->projectile_damage = 2;
    p->buster_medium_frames = 90;
    p->buster_big_frames = 138;
    p->buster_small_w = 8.0f;
    p->buster_small_h = 8.0f;
    p->buster_medium_w = 16.0f;
    p->buster_medium_h = 16.0f;
    p->buster_big_w = 24.0f;
    p->buster_big_h = 32.0f;
    p->kill_l = -32.0f;
    p->kill_t = -32.0f;
    p->kill_r = 704.0f;
    p->kill_b = 420.0f;
}

static void prlp2d_alias_defaults(PRLP2DWorld *w);

static int prlp2d_render_width(const PRLP2DWorld *w)
{
    int v;
    if (!w) return PRLP2D_W;
    v = w->display.video.config.resolution_width;
    if (v < 1) v = PRLP2D_W;
    if (v > PRLP2D_W) v = PRLP2D_W;
    return v;
}

static int prlp2d_render_height(const PRLP2DWorld *w)
{
    int v;
    if (!w) return PRLP2D_H;
    v = w->display.video.config.resolution_height;
    if (v < 1) v = PRLP2D_H;
    if (v > PRLP2D_H) v = PRLP2D_H;
    return v;
}

static int prlp2d_camera_width(const PRLP2DWorld *w)
{
    int v;
    if (!w) return PRLP2D_W;
    v = w->display.gameplay.config.camera_draw_width;
    return v > 0 ? v : PRLP2D_W;
}

static int prlp2d_camera_height(const PRLP2DWorld *w)
{
    int v;
    if (!w) return PRLP2D_H;
    v = w->display.gameplay.config.camera_draw_height;
    return v > 0 ? v : PRLP2D_H;
}

static int prlp2d_world_screen_x(const PRLP2DWorld *w, float x)
{
    return (int)(((x - w->cam_x) * (float)prlp2d_render_width(w)) / (float)prlp2d_camera_width(w));
}

static int prlp2d_world_screen_y(const PRLP2DWorld *w, float y)
{
    return (int)(((y - w->cam_y) * (float)prlp2d_render_height(w)) / (float)prlp2d_camera_height(w));
}

static int prlp2d_world_screen_w(const PRLP2DWorld *w, float v)
{
    int n;
    n = (int)((v * (float)prlp2d_render_width(w)) / (float)prlp2d_camera_width(w));
    return n > 0 ? n : 1;
}

static int prlp2d_world_screen_h(const PRLP2DWorld *w, float v)
{
    int n;
    n = (int)((v * (float)prlp2d_render_height(w)) / (float)prlp2d_camera_height(w));
    return n > 0 ? n : 1;
}

static int prlp2d_video_provider_apply(void *user, const gvc89_config *config,
                                  const gvc89_rect *presentation,
                                  int output_width, int output_height)
{
    PRLP2DWorld *w;
    (void)presentation;
    (void)output_width;
    (void)output_height;
    w = (PRLP2DWorld *)user;
    if (!w || !config) return 0;
    if (config->resolution_width < 1 || config->resolution_height < 1) return 0;
    if (config->resolution_width > PRLP2D_W || config->resolution_height > PRLP2D_H) return 0;
    if (!prlp2dp89_set_render_size(&w->presentation, config->resolution_width, config->resolution_height)) return 0;
    prlp2dp89_set_output_size(&w->presentation, output_width, output_height);
    w->fb = prlp2dp89_buffer(&w->presentation);
    return 1;
}

static int prlp2d_gameplay_provider_apply(void *user, const gpss89_config *config)
{
    PRLP2DWorld *w;
    w = (PRLP2DWorld *)user;
    if (!w || !config) return 0;
    w->cam_x = (float)config->camera_x;
    w->cam_y = (float)config->camera_y;
    return 1;
}

static void prlp2d_world_init(PRLP2DWorld *w, const char *root) {
    SA89_RenderProvider sprite_rp;
    memset(w, 0, sizeof(*w));
    prlp2d_strlcpy(w->root, root, PRLP2D_PATH);
    w->visual_mode = PRLP2D_VISUAL_WITHSPRITE;
    w->visual_overlay = 1;
    w->visual_hot_reload = 1;
    w->scripted_input_mode = PRLP2D_INPUT_DEFAULT;
    gs89_identity(&w->sprite_draw_scale);
    {
        char pcfg[PRLP2D_PATH];
        PRLP2D_SNPRINTF(pcfg, PRLP2D_PATH, "%s/config/GeneralConfig.cfg", root);
        prlp2dp89_init(&w->presentation, pcfg);
        w->fb = prlp2dp89_buffer(&w->presentation);
        prlp2dcf89_defaults(&w->camera_follow);
    }
    prlp2d_display89_init(&w->display);
    {
        gvc89_provider vp;
        gpss89_provider gp;
        char cfg_path[PRLP2D_PATH];
        char cfg_text[4096];
        FILE *cf;
        size_t got;
        memset(&vp, 0, sizeof(vp));
        vp.user = w;
        vp.apply_video = prlp2d_video_provider_apply;
        prlp2d_display89_set_video_provider(&w->display, &vp);
        memset(&gp, 0, sizeof(gp));
        gp.user = w;
        gp.apply_gameplay_screen = prlp2d_gameplay_provider_apply;
        prlp2d_display89_set_gameplay_provider(&w->display, &gp);
        PRLP2D_SNPRINTF(cfg_path, PRLP2D_PATH, "%s/config/GeneralConfig.cfg", root);
        cf = fopen(cfg_path, "rb");
        if (cf != NULL) {
            got = fread(cfg_text, 1U, sizeof(cfg_text) - 1U, cf);
            cfg_text[got] = '\0';
            fclose(cf);
            (void)prlp2d_display89_load_general_config(&w->display, cfg_text);
            (void)prlp2dp89_load_config_text(&w->presentation, cfg_text);
        }
        if (w->display.video.config.resolution_width > PRLP2D_W ||
            w->display.video.config.resolution_height > PRLP2D_H) {
            (void)gvc89_set_resolution(&w->display.video, PRLP2D_W, PRLP2D_H);
        }
        (void)gvc89_set_output_size(&w->display.video,
                                    w->display.window.config.client_width,
                                    w->display.window.config.client_height);
        (void)gvc89_apply(&w->display.video);
        (void)gpss89_apply(&w->display.gameplay);
    }
    (void)prlp2d_visual_debug_load_config(w);
    w->next_id = 1;
    w->active_actor = -1;
    prlp2d_profile_defaults(&w->actor_profile, "actor");
    prlp2d_profile_defaults(&w->projectile_profile, "projectile");
    ddsl_arena_init(&w->ddsl_arena_obj, w->ddsl_arena_mem.bytes, sizeof(w->ddsl_arena_mem.bytes));
    ddsl_store_init(&w->ddsl_store_obj);
    ddsl_runtime_init(&w->ddsl_runtime_obj, &w->ddsl_store_obj);
    ddsl_runtime_set_arena(&w->ddsl_runtime_obj, &w->ddsl_arena_obj);
    ddsl_program_bundle_init(&w->ddsl_bundle);
    w->ddsl_ast = NULL;
    w->fpi_ctx = NULL;
    w->rpyl_ctx = NULL;
#if defined(_WIN32)
    ihk_win32_async_backend_init(&w->input_hook_backend_state);
    ihk_win32_async_make_backend(&w->input_hook_backend_state, &w->input_hook_backend_iface);
    input_hook_init(&w->input_hook_ctx, &w->input_hook_backend_iface);
#endif
    prlp2d_alias_defaults(w);
    (void)prlp2d_sprite_stack_init(root);
    sprite_rp.draw = prlp2d_sprite_render_draw;
    sprite_rp.user = w;
    prlp2d_sprite_stack_set_render_provider(&sprite_rp);
    {
        char cfg_path[PRLP2D_PATH];
        char cfg_text[8192];
        FILE *cf;
        size_t got;
        PRLP2DTextOutputProvider89 tp;
        cfg_text[0] = '\0';
        PRLP2D_SNPRINTF(cfg_path, PRLP2D_PATH, "%s/config/GeneralConfig.cfg", root);
        cf = fopen(cfg_path, "rb");
        if (cf != NULL) {
            got = fread(cfg_text, 1U, sizeof(cfg_text) - 1U, cf);
            cfg_text[got] = '\0';
            fclose(cf);
        }
        (void)prlp2d_text89_init(root, cfg_text);
        memset(&tp, 0, sizeof(tp));
        tp.user = w;
        tp.blit_alpha = prlp2d_text_blit_alpha;
        tp.fill_rect = prlp2d_text_fill_rect;
        prlp2d_text89_set_output_provider(&tp);
        (void)prlp2d_audio89_init(root, prlp2d_asset_routes(), cfg_text);
    }
    textoverlay_runtime_init(&w->overlay_rt);
    textoverlay_config_default(&w->overlay_cfg);
    w->overlay_cfg.align_h = TEXT_OVERLAY_ALIGN_RIGHT;
    w->overlay_cfg.text_align_h = TEXT_OVERLAY_ALIGN_RIGHT;
    w->overlay_cfg.pos = TEXT_OVERLAY_POS_TOP;
    w->overlay_cfg.screen_margin_x = 6;
    w->overlay_cfg.screen_margin_y = 6;
    w->overlay_cfg.pad = 2;
    w->overlay_cfg.size = 1;
    w->overlay_cfg.fallback_char_w = 6;
    w->overlay_cfg.fallback_char_h = 8;
    w->overlay_cfg.use_fallback_metrics = 1;
    w->overlay_cfg.draw_box = 1;
#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
    w->overlay_cfg.use_runtime_cache = 1;
#endif
    w->overlay_backend.user_data = w;
    w->overlay_backend.draw_filled_rect = NULL;
    w->overlay_backend.draw_text = NULL;
    w->overlay_backend.measure_text = NULL;
    w->overlay_ready = 0;
    w->ui_draw_api.user = w;
    w->ui_draw_api.draw_rect = prlp2d_ui_draw_rect;
    w->ui_draw_api.draw_frame = prlp2d_ui_draw_frame;
    w->ui_draw_api.draw_text = prlp2d_ui_draw_text;
    w->ui_draw_api.draw_line = prlp2d_ui_draw_line;
    (void)prlp2d_primitive_stack_init(&w->ui_draw_api, prlp2d_sprite_verbs());
    (void)prlp2d_text89_register_droverb(prlp2d_droverbs(), 120);
    w->ui_ready = 0;
    w->ui_menu_open = 1;
}


static void prlp2d_input_poll_live(PRLP2DWorld *w) {
#if defined(_WIN32)
    int i;
    input_hook_update(&w->input_hook_ctx);
    for (i = 0; i < PRLP2D_KEY_COUNT; i++) {
        w->input.key[i] = input_hook_kb_down(&w->input_hook_ctx, (ihk_u8)i) ? 1 : 0;
    }
#else
    (void)w;
#endif
}

static void prlp2d_world_shutdown(PRLP2DWorld *w) {
    if (w == NULL) return;
    if (w->fpi_ctx != NULL) {
        fpi_destroy(w->fpi_ctx);
        w->fpi_ctx = NULL;
    }
    if (w->rpyl_ctx != NULL) {
        rpyl_destroy(w->rpyl_ctx);
        w->rpyl_ctx = NULL;
    }
#if defined(_WIN32)
    input_hook_shutdown(&w->input_hook_ctx);
#endif
    prlp2d_audio89_shutdown();
    prlp2d_text89_shutdown();
    prlp2d_primitive_stack_shutdown();
    prlp2d_sprite_stack_shutdown();
    prlp2dp89_shutdown(&w->presentation);
}


static void prlp2d_boot_ui_stack(PRLP2DWorld *w) {
    PRLP2DUP_Host host;
    if (w == NULL) return;
    memset(&host, 0, sizeof(host));
    host.user = w;
    host.log = prlp2d_host_log;
    host.set_int = prlp2d_host_set_int;
    host.set_str = prlp2d_host_set_str;
    prlp2d_upgrade_pack_init(&host);
    w->ui_ready = prlp2d_upgrade_pack_ready();
}

static void prlp2d_path_join(PRLP2DWorld *w, const char *rel, char *out) {
    PRLP2D_SNPRINTF(out, PRLP2D_PATH, "%s/%s", w->root, rel);
}

static int prlp2d_key_from_name(const char *s) {
    input_key89 key;
    unsigned int usage;
    if (s == NULL) return -1;
    key = input_keys89_from_name(s);
    if (key == INPUT_KEY89_NONE) return -1;
    if (!input_keys89_keyboard_usage(key, &usage)) return -1;
    if (usage >= (unsigned int)PRLP2D_KEY_COUNT) return -1;
    return (int)usage;
}

static void prlp2d_alias_add(PRLP2DWorld *w, const char *name, int key) {
    int i;
    if (key < 0 || key >= PRLP2D_KEY_COUNT || name == NULL) return;
    for (i = 0; i < w->alias_count; i++) {
        if (w->alias[i].used && strcmp(w->alias[i].name, name) == 0 && w->alias[i].key == key) return;
    }
    if (w->alias_count < PRLP2D_MAX_ACTION_ALIAS) {
        w->alias[w->alias_count].used = 1;
        prlp2d_strlcpy(w->alias[w->alias_count].name, name, PRLP2D_NAME);
        w->alias[w->alias_count].key = key;
        w->alias_count++;
    }
}

static void prlp2d_alias_defaults(PRLP2DWorld *w) {
    prlp2d_alias_add(w, "walkleft", PRLP2D_KEY_LEFT);
    prlp2d_alias_add(w, "walkright", PRLP2D_KEY_RIGHT);
    prlp2d_alias_add(w, "jump", PRLP2D_KEY_SPACE);
    prlp2d_alias_add(w, "dash", PRLP2D_KEY_SHIFT);
    prlp2d_alias_add(w, "shoot", PRLP2D_KEY_F);
    prlp2d_alias_add(w, "saber", PRLP2D_KEY_Q);
    prlp2d_alias_add(w, "switch_actor", PRLP2D_KEY_TAB);
    prlp2d_alias_add(w, "up", PRLP2D_KEY_UP);
}


static int prlp2d_alias_down(PRLP2DWorld *w, const char *name) {
    int i;
    int k;
    int found_alias;
    found_alias = 0;
    for (i = 0; i < w->alias_count; i++) {
        if (w->alias[i].used && strcmp(w->alias[i].name, name) == 0) {
            found_alias = 1;
            if (prlp2d_key_down(&w->input, w->alias[i].key)) return 1;
        }
    }
    if (found_alias) return 0;
    k = prlp2d_key_from_name(name);
    if (k >= 0) return prlp2d_key_down(&w->input, k);
    return 0;
}

static int prlp2d_alias_press(PRLP2DWorld *w, const char *name) {
    int i;
    int k;
    int found_alias;
    found_alias = 0;
    for (i = 0; i < w->alias_count; i++) {
        if (w->alias[i].used && strcmp(w->alias[i].name, name) == 0) {
            found_alias = 1;
            if (prlp2d_key_press(&w->input, w->alias[i].key)) return 1;
        }
    }
    if (found_alias) return 0;
    k = prlp2d_key_from_name(name);
    if (k >= 0) return prlp2d_key_press(&w->input, k);
    return 0;
}

static int prlp2d_alias_release(PRLP2DWorld *w, const char *name) {
    int i;
    int k;
    int found_alias;
    found_alias = 0;
    for (i = 0; i < w->alias_count; i++) {
        if (w->alias[i].used && strcmp(w->alias[i].name, name) == 0) {
            found_alias = 1;
            if (prlp2d_key_release(&w->input, w->alias[i].key)) return 1;
        }
    }
    if (found_alias) return 0;
    k = prlp2d_key_from_name(name);
    if (k >= 0) return prlp2d_key_release(&w->input, k);
    return 0;
}

static void prlp2d_sanitize_word(const char *in, char *out, int cap) {
    int i;
    int j;
    if (cap <= 0) return;
    j = 0;
    for (i = 0; in != NULL && in[i] != '\0' && j < cap - 1; i++) {
        char c;
        c = in[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) out[j++] = c;
        else if (c == '-') { if (j < cap - 2) { out[j++] = 'm'; } }
        else if (c == '.') { out[j++] = 'p'; }
        else out[j++] = '_';
    }
    out[j] = '\0';
}

static void prlp2d_ddsl_condition_key(PRLP2DDdslCond *c, char *out, int cap) {
    char a[48];
    char b[48];
    if (cap <= 0) return;
    out[0] = '\0';
    if (strcmp(c->op, "key") == 0 || strcmp(c->op, "key_hold") == 0 || strcmp(c->op, "key_press") == 0 || strcmp(c->op, "key_release") == 0 || strcmp(c->op, "key_none") == 0 || strcmp(c->op, "key_not") == 0) {
        PRLP2D_SNPRINTF(out, cap, "%s_keyoralias", c->op);
        return;
    }
    if (strcmp(c->op, "place_meeting") == 0 || strcmp(c->op, "place_free") == 0) {
        prlp2d_sanitize_word(c->arg, a, sizeof(a));
        prlp2d_sanitize_word(c->arg2, b, sizeof(b));
        PRLP2D_SNPRINTF(out, cap, "%s_%s_%s", c->op, a, b);
        return;
    }
    if (strcmp(c->op, "time_every") == 0 || strcmp(c->op, "frame_every") == 0 || strcmp(c->op, "frame_gt") == 0 || strcmp(c->op, "frame_lt") == 0) {
        prlp2d_sanitize_word(c->arg, a, sizeof(a));
        PRLP2D_SNPRINTF(out, cap, "%s_%s", c->op, a);
        return;
    }
    if (strcmp(c->op, "bool") == 0) {
        prlp2d_sanitize_word(c->arg, out, cap);
        return;
    }
    if (strcmp(c->op, ">") == 0 || strcmp(c->op, "<") == 0 || strcmp(c->op, "=") == 0 || strcmp(c->op, "==") == 0 || strcmp(c->op, "!=") == 0) {
        char opword[8];
        prlp2d_sanitize_word(c->arg, a, sizeof(a));
        prlp2d_sanitize_word(c->arg2, b, sizeof(b));
        if (strcmp(c->op, ">") == 0) prlp2d_strlcpy(opword, "gt", sizeof(opword));
        else if (strcmp(c->op, "<") == 0) prlp2d_strlcpy(opword, "lt", sizeof(opword));
        else if (strcmp(c->op, "!=") == 0) prlp2d_strlcpy(opword, "ne", sizeof(opword));
        else prlp2d_strlcpy(opword, "eq", sizeof(opword));
        PRLP2D_SNPRINTF(out, cap, "%s_%s_%s", a, opword, b);
        return;
    }
    prlp2d_sanitize_word(c->arg, out, cap);
}

static void prlp2d_ddsl_source_append(PRLP2DWorld *w, const char *txt) {
    int n;
    int room;
    if (txt == NULL) return;
    n = (int)strlen(txt);
    room = PRLP2D_DDSL_OFFICIAL_SOURCE_CAP - w->ddsl_official_len - 1;
    if (room <= 0) return;
    if (n > room) n = room;
    memcpy(w->ddsl_official_source + w->ddsl_official_len, txt, (size_t)n);
    w->ddsl_official_len += n;
    w->ddsl_official_source[w->ddsl_official_len] = '\0';
}

static void prlp2d_ddsl_append_rule_text(char *dst, int cap, int *len, const char *txt) {
    int n;
    int room;
    if (dst == NULL || len == NULL || txt == NULL || cap <= 0) return;
    n = (int)strlen(txt);
    room = cap - *len - 1;
    if (room <= 0) return;
    if (n > room) n = room;
    memcpy(dst + *len, txt, (size_t)n);
    *len += n;
    dst[*len] = '\0';
}

static void prlp2d_ddsl_append_official_rule(PRLP2DWorld *w, PRLP2DDdslRule *r) {
    int i;
    int len;
    char key[96];
    char line[384];
    char action[64];
    char value[64];
    if (r == NULL || !r->used) return;
    r->official_source[0] = '\0';
    r->official_ast = NULL;
    len = 0;
    prlp2d_ddsl_append_rule_text(r->official_source, (int)sizeof(r->official_source), &len, "if ");
    for (i = 0; i < r->cond_count; i++) {
        if (i > 0) prlp2d_ddsl_append_rule_text(r->official_source, (int)sizeof(r->official_source), &len, " and ");
        prlp2d_ddsl_condition_key(&r->cond[i], key, sizeof(key));
        PRLP2D_SNPRINTF(line, sizeof(line), "%s == 1", key);
        prlp2d_ddsl_append_rule_text(r->official_source, (int)sizeof(r->official_source), &len, line);
    }
    prlp2d_sanitize_word(r->action, action, sizeof(action));
    if (r->arg1[0] == '\0') {
        prlp2d_strlcpy(value, "1", sizeof(value));
    } else if (r->arg2[0] != '\0') {
        char a[48];
        char b[48];
        const char *ap;
        const char *bp;
        int alen;
        int blen;
        ap = r->arg1;
        bp = r->arg2;
        alen = (int)strlen(ap);
        blen = (int)strlen(bp);
        if (alen >= 2 && ((ap[0] == '"' && ap[alen - 1] == '"') || (ap[0] == '\'' && ap[alen - 1] == '\''))) {
            int j;
            for (j = 1; j < alen - 1 && j < (int)sizeof(a); ++j) a[j - 1] = ap[j];
            a[j - 1] = '\0';
            ap = a;
        }
        if (blen >= 2 && ((bp[0] == '"' && bp[blen - 1] == '"') || (bp[0] == '\'' && bp[blen - 1] == '\''))) {
            int j;
            for (j = 1; j < blen - 1 && j < (int)sizeof(b); ++j) b[j - 1] = bp[j];
            b[j - 1] = '\0';
            bp = b;
        }
        if (strcmp(action, "show") == 0 || strcmp(action, "audio_play") == 0 ||
            strcmp(action, "sound") == 0 || strcmp(action, "play_sound") == 0 ||
            strcmp(action, "audio_bus_gain") == 0 || strcmp(action, "audio_bus_mute") == 0)
            PRLP2D_SNPRINTF(value, sizeof(value), "\"%s|%s\"", ap, bp);
        else
            PRLP2D_SNPRINTF(value, sizeof(value), "\"%sx%s\"", ap, bp);
    } else if (isdigit((unsigned char)r->arg1[0]) || r->arg1[0] == '-' || r->arg1[0] == '+') {
        prlp2d_strlcpy(value, r->arg1, sizeof(value));
    } else {
        const char *sp;
        char unquoted[48];
        int slen;
        sp = r->arg1;
        slen = (int)strlen(sp);
        if (slen >= 2 && ((sp[0] == '"' && sp[slen - 1] == '"') || (sp[0] == '\'' && sp[slen - 1] == '\''))) {
            int j;
            for (j = 1; j < slen - 1 && j < (int)sizeof(unquoted); ++j) unquoted[j - 1] = sp[j];
            unquoted[j - 1] = '\0';
            sp = unquoted;
        }
        PRLP2D_SNPRINTF(value, sizeof(value), "\"%s\"", sp);
    }
    PRLP2D_SNPRINTF(line, sizeof(line), " then %s = %s\n", action, value);
    prlp2d_ddsl_append_rule_text(r->official_source, (int)sizeof(r->official_source), &len, line);
    prlp2d_ddsl_source_append(w, r->official_source);
}

static int prlp2d_ddsl_compile_official(PRLP2DWorld *w) {
    ddsl_error err;
    ddsl_token_vec toks;
    ddsl_program *prog;
    int ok;
    int i;
    int ready;
    ddsl_error_clear(&err);
    ddsl_arena_reset(&w->ddsl_arena_obj);
    ddsl_program_bundle_init(&w->ddsl_bundle);
    w->ddsl_ast = NULL;
    ready = 0;
    for (i = 0; i < w->ddsl_count; i++) {
        w->ddsl[i].official_ast = NULL;
        if (!w->ddsl[i].used || w->ddsl[i].official_source[0] == '\0') continue;
        ok = ddsl_lex_all(w->ddsl[i].official_source, &toks, &err);
        if (ok) {
            ok = ddsl_parse_program(&toks, &w->ddsl_arena_obj, &prog, &err);
            ddsl_tokens_reset(&toks);
            if (ok && prog != NULL) {
                w->ddsl[i].official_ast = prog;
                ready++;
            }
        }
    }
    w->ddsl_official_ready = ready > 0 ? 1 : 0;
    return w->ddsl_official_ready;
}

static void prlp2d_ddsl_add_rule(PRLP2DWorld *w, char tok[PRLP2D_MAX_TOK][PRLP2D_NAME], int n) {
    PRLP2DDdslRule *r;
    int i;
    int then_i;
    int ci;
    if (n < 4) return;
    if (strcmp(tok[0], "if") != 0) return;
    then_i = -1;
    for (i = 1; i < n; i++) {
        if (strcmp(tok[i], "then") == 0) { then_i = i; break; }
    }
    if (then_i < 0 || then_i + 1 >= n) return;
    if (w->ddsl_count >= PRLP2D_MAX_DDSL_RULES) return;
    r = &w->ddsl[w->ddsl_count++];
    memset(r, 0, sizeof(*r));
    r->used = 1;
    ci = 1;
    while (ci < then_i && r->cond_count < PRLP2D_MAX_DDSL_CONDS) {
        PRLP2DDdslCond *c;
        c = &r->cond[r->cond_count];
        if (strcmp(tok[ci], "and") == 0) { ci++; continue; }
        if (ci + 1 < then_i && (strcmp(tok[ci], "key_hold") == 0 || strcmp(tok[ci], "key_press") == 0 || strcmp(tok[ci], "key_release") == 0 || strcmp(tok[ci], "key_none") == 0 || strcmp(tok[ci], "key_not") == 0 || strcmp(tok[ci], "key") == 0)) {
            prlp2d_strlcpy(c->op, tok[ci], PRLP2D_NAME);
            prlp2d_strlcpy(c->arg, tok[ci + 1], PRLP2D_NAME);
            r->cond_count++;
            ci += 2;
            continue;
        }
        if (ci + 2 < then_i && (strcmp(tok[ci], "place_meeting") == 0 || strcmp(tok[ci], "place_free") == 0)) {
            prlp2d_strlcpy(c->op, tok[ci], PRLP2D_NAME);
            prlp2d_strlcpy(c->arg, tok[ci + 1], PRLP2D_NAME);
            prlp2d_strlcpy(c->arg2, tok[ci + 2], PRLP2D_NAME);
            r->cond_count++;
            ci += 3;
            continue;
        }
        if (ci + 1 < then_i && (strcmp(tok[ci], "time_every") == 0 || strcmp(tok[ci], "frame_every") == 0 || strcmp(tok[ci], "frame_gt") == 0 || strcmp(tok[ci], "frame_lt") == 0)) {
            prlp2d_strlcpy(c->op, tok[ci], PRLP2D_NAME);
            prlp2d_strlcpy(c->arg, tok[ci + 1], PRLP2D_NAME);
            r->cond_count++;
            ci += 2;
            continue;
        }
        if (ci + 2 < then_i && (strcmp(tok[ci + 1], "=") == 0 || strcmp(tok[ci + 1], "==") == 0 || strcmp(tok[ci + 1], "!=") == 0 || strcmp(tok[ci + 1], ">") == 0 || strcmp(tok[ci + 1], "<") == 0)) {
            prlp2d_strlcpy(c->op, tok[ci + 1], PRLP2D_NAME);
            prlp2d_strlcpy(c->arg, tok[ci], PRLP2D_NAME);
            prlp2d_strlcpy(c->arg2, tok[ci + 2], PRLP2D_NAME);
            r->cond_count++;
            ci += 3;
            continue;
        }
        /* boolean condition such as on_ground / off_ground / wall_left */
        prlp2d_strlcpy(c->op, "bool", PRLP2D_NAME);
        prlp2d_strlcpy(c->arg, tok[ci], PRLP2D_NAME);
        r->cond_count++;
        ci++;
    }
    prlp2d_strlcpy(r->action, tok[then_i + 1], PRLP2D_NAME);
    if (then_i + 2 < n) prlp2d_strlcpy(r->arg1, tok[then_i + 2], PRLP2D_NAME);
    if (then_i + 3 < n) prlp2d_strlcpy(r->arg2, tok[then_i + 3], PRLP2D_NAME);
    prlp2d_ddsl_append_official_rule(w, r);
}

static void prlp2d_load_ddsl2(PRLP2DWorld *w, const char *rel) {
    char path[PRLP2D_PATH];
    char line[256];
    char tmp[256];
    char tok[PRLP2D_MAX_TOK][PRLP2D_NAME];
    FILE *f;
    int in_projectile;
    int n;
    PRLP2DProfile *p;
    prlp2d_path_join(w, rel, path);
    f = fopen(path, "r");
    if (f == NULL) return;
    in_projectile = 0;
    while (fgets(line, sizeof(line), f) != NULL) {
        prlp2d_trim(line);
        if (line[0] == '\0' || line[0] == '#') continue;
        prlp2d_strlcpy(tmp, line, 256);
        n = prlp2d_split(tmp, tok);
        if (n <= 0) continue;
        if (strcmp(tok[0], "profile") == 0 && n >= 2) {
            in_projectile = strcmp(tok[1], "projectile") == 0;
            continue;
        }
        if (strcmp(tok[0], "end") == 0) {
            in_projectile = 0;
            continue;
        }
        if (strcmp(tok[0], "if") == 0) {
            prlp2d_ddsl_add_rule(w, tok, n);
            continue;
        }
        p = in_projectile ? &w->projectile_profile : &w->actor_profile;
        if (strcmp(tok[0], "enable") == 0 && n >= 3) {
            if (strcmp(tok[1], "gravity") == 0) p->use_gravity = atoi(tok[2]);
            if (strcmp(tok[1], "friction_ground") == 0) p->use_friction_ground = atoi(tok[2]);
            if (strcmp(tok[1], "friction_air") == 0) p->use_friction_air = atoi(tok[2]);
            if (strcmp(tok[1], "wall_slide") == 0) p->use_wall_slide = atoi(tok[2]);
            if (strcmp(tok[1], "wall_jump") == 0) p->use_wall_jump = atoi(tok[2]);
            if (strcmp(tok[1], "dash") == 0) p->use_dash = atoi(tok[2]);
            if (strcmp(tok[1], "smoothing") == 0) p->use_smoothing = atoi(tok[2]);
        } else if (strcmp(tok[0], "gravity") == 0 && n >= 2) p->gravity = (float)atof(tok[1]);
        else if (strcmp(tok[0], "accel_ground") == 0 && n >= 2) p->accel_ground = (float)atof(tok[1]);
        else if (strcmp(tok[0], "accel_air") == 0 && n >= 2) p->accel_air = (float)atof(tok[1]);
        else if (strcmp(tok[0], "max_run") == 0 && n >= 2) p->max_run = (float)atof(tok[1]);
        else if (strcmp(tok[0], "friction_ground") == 0 && n >= 2) p->friction_ground = (float)atof(tok[1]);
        else if (strcmp(tok[0], "friction_air") == 0 && n >= 2) p->friction_air = (float)atof(tok[1]);
        else if (strcmp(tok[0], "jump_speed") == 0 && n >= 2) p->jump_speed = (float)atof(tok[1]);
        else if (strcmp(tok[0], "max_fall") == 0 && n >= 2) p->max_fall = (float)atof(tok[1]);
        else if (strcmp(tok[0], "wall_slide_speed") == 0 && n >= 2) p->wall_slide_speed = (float)atof(tok[1]);
        else if (strcmp(tok[0], "wall_jump_x") == 0 && n >= 2) p->wall_jump_x = (float)atof(tok[1]);
        else if (strcmp(tok[0], "wall_jump_y") == 0 && n >= 2) p->wall_jump_y = (float)atof(tok[1]);
        else if (strcmp(tok[0], "dash_speed") == 0 && n >= 2) p->dash_speed = (float)atof(tok[1]);
        else if (strcmp(tok[0], "dash_frames") == 0 && n >= 2) p->dash_frames = atoi(tok[1]);
        else if (strcmp(tok[0], "shoot_speed") == 0 && n >= 2) p->shoot_speed = (float)atof(tok[1]);
        else if (strcmp(tok[0], "shoot_cooldown") == 0 && n >= 2) p->shoot_cooldown = atoi(tok[1]);
        else if (strcmp(tok[0], "buster_medium_frames") == 0 && n >= 2) p->buster_medium_frames = atoi(tok[1]);
        else if (strcmp(tok[0], "buster_big_frames") == 0 && n >= 2) p->buster_big_frames = atoi(tok[1]);
        else if (strcmp(tok[0], "buster_small_size") == 0 && n >= 3) { p->buster_small_w = (float)atof(tok[1]); p->buster_small_h = (float)atof(tok[2]); }
        else if (strcmp(tok[0], "buster_medium_size") == 0 && n >= 3) { p->buster_medium_w = (float)atof(tok[1]); p->buster_medium_h = (float)atof(tok[2]); }
        else if (strcmp(tok[0], "buster_big_size") == 0 && n >= 3) { p->buster_big_w = (float)atof(tok[1]); p->buster_big_h = (float)atof(tok[2]); }
        else if (strcmp(tok[0], "lifetime") == 0 && n >= 2) p->projectile_lifetime = atoi(tok[1]);
        else if (strcmp(tok[0], "damage") == 0 && n >= 2) p->projectile_damage = atoi(tok[1]);
        else if (strcmp(tok[0], "bounds_kill") == 0 && n >= 5) {
            p->kill_l = (float)atof(tok[1]);
            p->kill_t = (float)atof(tok[2]);
            p->kill_r = (float)atof(tok[3]);
            p->kill_b = (float)atof(tok[4]);
        }
    }
    fclose(f);
    (void)prlp2d_ddsl_compile_official(w);
}

static int prlp2d_kind_from_name(const char *s) {
    if (strcmp(s, "actor") == 0) return PRLP2D_KIND_ACTOR;
    if (strcmp(s, "solid") == 0) return PRLP2D_KIND_SOLID;
    if (strcmp(s, "projectile") == 0) return PRLP2D_KIND_PROJECTILE;
    if (strcmp(s, "pickup") == 0) return PRLP2D_KIND_PICKUP;
    if (strcmp(s, "enemy") == 0) return PRLP2D_KIND_ENEMY;
    if (strcmp(s, "visual") == 0) return PRLP2D_KIND_VISUAL;
    return PRLP2D_KIND_NONE;
}

static void prlp2d_entity_sync_transform(PRLP2DEntity *e);

static PRLP2DObjectDef *prlp2d_find_def(PRLP2DWorld *w, const char *name) {
    int i;
    for (i = 0; i < w->def_count; i++) {
        if (w->defs[i].used && strcmp(w->defs[i].name, name) == 0) return &w->defs[i];
    }
    return NULL;
}

static PRLP2DObjectDef *prlp2d_load_gfo(PRLP2DWorld *w, const char *name) {
    char rel[PRLP2D_PATH];
    char path[PRLP2D_PATH];
    char line[256];
    char tmp[256];
    char tok[PRLP2D_MAX_TOK][PRLP2D_NAME];
    FILE *f;
    PRLP2DObjectDef *d;
    int n;
    d = prlp2d_find_def(w, name);
    if (d != NULL) return d;
    if (w->def_count >= PRLP2D_MAX_OBJ) return NULL;
    PRLP2D_SNPRINTF(rel, PRLP2D_PATH, "objects/%s.gfo", name);
    prlp2d_path_join(w, rel, path);
    f = fopen(path, "r");
    if (f == NULL) return NULL;
    d = &w->defs[w->def_count++];
    memset(d, 0, sizeof(*d));
    d->used = 1;
    d->w = 16.0f;
    d->h = 16.0f;
    d->hp = 1;
    d->max_hp = 1;
    d->draw_body = 1;
    gs89_identity(&d->graphic_scale);
    while (fgets(line, sizeof(line), f) != NULL) {
        prlp2d_trim(line);
        if (line[0] == '\0' || line[0] == '#') continue;
        prlp2d_strlcpy(tmp, line, 256);
        n = prlp2d_split(tmp, tok);
        if (n <= 0) continue;
        if (strcmp(tok[0], "object") == 0 && n >= 2) prlp2d_strlcpy(d->name, tok[1], PRLP2D_NAME);
        else if (strcmp(tok[0], "kind") == 0 && n >= 2) {
            prlp2d_strlcpy(d->kind_name, tok[1], PRLP2D_NAME);
            d->kind = prlp2d_kind_from_name(tok[1]);
        } else if (strcmp(tok[0], "sprite") == 0 && n >= 2) prlp2d_strlcpy(d->sprite, tok[1], PRLP2D_PATH);
        else if (strcmp(tok[0], "visual_child") == 0 && n >= 2) prlp2d_strlcpy(d->visual_child, tok[1], PRLP2D_NAME);
        else if (strcmp(tok[0], "sprite_mode") == 0 && n >= 2) d->sprite_tile = strcmp(tok[1], "tile") == 0 || strcmp(tok[1], "repeat") == 0;
        else if (strcmp(tok[0], "attach_anchor") == 0 && n >= 2) {
            if (strcmp(tok[1], "feet") == 0) d->attach_anchor = PRLP2D_ATTACH_FEET;
            else if (strcmp(tok[1], "bottom_center") == 0) d->attach_anchor = PRLP2D_ATTACH_BOTTOM_CENTER;
            else d->attach_anchor = PRLP2D_ATTACH_NONE;
        }
        else if (strcmp(tok[0], "inherit_facing") == 0 && n >= 2) d->inherit_facing = atoi(tok[1]) != 0;
        else if (strcmp(tok[0], "draw_body") == 0 && n >= 2) d->draw_body = atoi(tok[1]) != 0;
        else if ((strcmp(tok[0], "graphic_scale") == 0 || strcmp(tok[0], "graphicscale") == 0) && n >= 2) {
            int sx;
            int sy;
            sx = atoi(tok[1]);
            sy = n >= 3 ? atoi(tok[2]) : sx;
            (void)gs89_set_factor_ratio(&d->graphic_scale, sx, 1, sy, 1);
        }
        else if ((strcmp(tok[0], "graphic_scale_percent") == 0 || strcmp(tok[0], "graphicscale_percent") == 0) && n >= 2) {
            int sx;
            int sy;
            sx = atoi(tok[1]);
            sy = n >= 3 ? atoi(tok[2]) : sx;
            (void)gs89_set_percent(&d->graphic_scale, sx, sy);
        }
        else if ((strcmp(tok[0], "graphic_size") == 0 || strcmp(tok[0], "graphicsize") == 0 || strcmp(tok[0], "graphic_stretch") == 0) && n >= 3) {
            (void)gs89_set_target(&d->graphic_scale, atoi(tok[1]), atoi(tok[2]));
        }
        else if (strcmp(tok[0], "script") == 0 && n >= 2) prlp2d_strlcpy(d->script, tok[1], PRLP2D_PATH);
        else if (strcmp(tok[0], "x") == 0 && n >= 2) d->x = (float)atof(tok[1]);
        else if (strcmp(tok[0], "y") == 0 && n >= 2) d->y = (float)atof(tok[1]);
        else if (strcmp(tok[0], "w") == 0 && n >= 2) d->w = (float)atof(tok[1]);
        else if (strcmp(tok[0], "h") == 0 && n >= 2) d->h = (float)atof(tok[1]);
        else if (strcmp(tok[0], "hp") == 0 && n >= 2) d->hp = atoi(tok[1]);
        else if (strcmp(tok[0], "max_hp") == 0 && n >= 2) d->max_hp = atoi(tok[1]);
        else if (strcmp(tok[0], "solid") == 0 && n >= 2) d->solid = atoi(tok[1]);
        else if (strcmp(tok[0], "control") == 0 && n >= 2) d->control = atoi(tok[1]);
        else if (strcmp(tok[0], "pickup") == 0 && n >= 3) {
            if (strcmp(tok[1], "heal") == 0) d->pickup_type = PRLP2D_PICK_HEAL;
            if (strcmp(tok[1], "weapon") == 0) d->pickup_type = PRLP2D_PICK_WEAPON;
            if (strcmp(tok[1], "heart") == 0) d->pickup_type = PRLP2D_PICK_HEART;
            d->pickup_amount = atoi(tok[2]);
        }
    }
    fclose(f);
    if (d->name[0] == '\0') prlp2d_strlcpy(d->name, name, PRLP2D_NAME);
    return d;
}

static void prlp2d_entity_release_sprite(PRLP2DEntity *e)
{
    if (e == NULL) return;
    if (e->sprite_player != SA89_INVALID_ID) {
        sa89_player_destroy(prlp2d_sprite_assets(), e->sprite_player);
        e->sprite_player = SA89_INVALID_ID;
    }
    e->sprite_asset = SA89_INVALID_ID;
}

static void prlp2d_entity_deactivate(PRLP2DWorld *w, PRLP2DEntity *e)
{
    int i;
    int id;
    if (e == NULL) return;
    id = e->id;
    prlp2d_entity_release_sprite(e);
    e->active = 0;
    if (w == NULL) return;
    for (i = 0; i < PRLP2D_MAX_ENT; ++i) {
        if (w->ent[i].active && w->ent[i].parent_id == id)
            prlp2d_entity_deactivate(w, &w->ent[i]);
    }
}

static void prlp2d_entity_bind_sprite(PRLP2DWorld *w, PRLP2DEntity *e, const PRLP2DObjectDef *d)
{
    sa89_id asset_id;
    sa89_id player_id;
    (void)w;
    if (e == NULL || d == NULL) return;
    e->sprite_asset = SA89_INVALID_ID;
    e->sprite_player = SA89_INVALID_ID;
    if (!d->sprite[0] || !prlp2d_sprite_stack_ready()) return;
    if (!prlp2d_sprite_stack_resolve_asset(d->sprite, &asset_id)) return;
    player_id = sa89_player_create(prlp2d_sprite_assets());
    if (player_id == SA89_INVALID_ID) return;
    if (!sa89_player_play(prlp2d_sprite_assets(), player_id, asset_id, "default")) {
        sa89_player_destroy(prlp2d_sprite_assets(), player_id);
        return;
    }
    prlp2d_strlcpy(e->sprite, d->sprite, PRLP2D_PATH);
    e->sprite_asset = asset_id;
    e->sprite_player = player_id;
}

static PRLP2DEntity *prlp2d_spawn(PRLP2DWorld *w, const char *name, float x, float y) {
    int i;
    PRLP2DObjectDef *d;
    PRLP2DEntity *e;
    d = prlp2d_load_gfo(w, name);
    if (d == NULL) return NULL;
    for (i = 0; i < PRLP2D_MAX_ENT; i++) {
        if (!w->ent[i].active) {
            e = &w->ent[i];
            memset(e, 0, sizeof(*e));
            e->sprite_asset = SA89_INVALID_ID;
            e->sprite_player = SA89_INVALID_ID;
            e->parent_id = -1;
            e->active = 1;
            e->id = w->next_id++;
            prlp2d_strlcpy(e->name, name, PRLP2D_NAME);
            e->kind = d->kind;
            e->x = x;
            e->y = y;
            e->w = d->w;
            e->h = d->h;
            e->hp = d->hp;
            e->max_hp = d->max_hp;
            e->solid = d->solid;
            e->control = d->control;
            e->facing = 1;
            e->sensor_frame = -1;
            e->pickup_type = d->pickup_type;
            e->pickup_amount = d->pickup_amount;
            e->sprite_tile = d->sprite_tile;
            e->attach_anchor = d->attach_anchor;
            e->inherit_facing = d->inherit_facing;
            e->draw_body = d->draw_body;
            e->graphic_scale = d->graphic_scale;
            gx2_transform2d_init_identity(&e->transform);
            prlp2d_entity_sync_transform(e);
            prlp2d_entity_bind_sprite(w, e, d);
            if (e->control && w->active_actor < 0) w->active_actor = i;
            if (d->visual_child[0]) {
                PRLP2DEntity *child;
                child = prlp2d_spawn(w, d->visual_child, x, y);
                if (child != NULL) child->parent_id = e->id;
            }
            return e;
        }
    }
    return NULL;
}

static PRLP2DEntity *prlp2d_spawn_solid(PRLP2DWorld *w, const char *name, float x, float y, float ww, float hh) {
    PRLP2DEntity *e;
    e = prlp2d_spawn(w, "wall", x, y);
    if (e != NULL) {
        prlp2d_strlcpy(e->name, name, PRLP2D_NAME);
        e->kind = PRLP2D_KIND_SOLID;
        e->solid = 1;
        e->w = ww;
        e->h = hh;
    }
    return e;
}

static PRLP2DEntity *prlp2d_visual_target(PRLP2DWorld *w, PRLP2DEntity *e)
{
    int i;
    if (!w || !e) return NULL;
    if (e->kind == PRLP2D_KIND_VISUAL) return e;
    for (i = 0; i < PRLP2D_MAX_ENT; ++i) {
        if (w->ent[i].active && w->ent[i].kind == PRLP2D_KIND_VISUAL && w->ent[i].parent_id == e->id) return &w->ent[i];
    }
    return e;
}

static int prlp2d_apply_graphic_scale_factor(PRLP2DWorld *w, PRLP2DEntity *e, int sx, int sy)
{
    PRLP2DEntity *v;
    v = prlp2d_visual_target(w, e);
    if (!v) return 0;
    return gs89_set_factor_ratio(&v->graphic_scale, sx, 1, sy, 1);
}

static int prlp2d_apply_graphic_scale_percent(PRLP2DWorld *w, PRLP2DEntity *e, int sx, int sy)
{
    PRLP2DEntity *v;
    v = prlp2d_visual_target(w, e);
    if (!v) return 0;
    return gs89_set_percent(&v->graphic_scale, sx, sy);
}

static int prlp2d_apply_graphic_size(PRLP2DWorld *w, PRLP2DEntity *e, int width, int height)
{
    PRLP2DEntity *v;
    v = prlp2d_visual_target(w, e);
    if (!v) return 0;
    return gs89_set_target(&v->graphic_scale, width, height);
}

static int prlp2d_parse_int_pair(const char *text, int *out_a, int *out_b)
{
    char buf[64];
    char *sep;
    if (!text || !out_a || !out_b) return 0;
    prlp2d_strlcpy(buf, text, (int)sizeof(buf));
    sep = strchr(buf, 'x');
    if (!sep) sep = strchr(buf, ',');
    if (!sep) sep = strchr(buf, ':');
    if (!sep) return 0;
    *sep = '\0';
    *out_a = atoi(buf);
    *out_b = atoi(sep + 1);
    return 1;
}

static void prlp2d_load_room(PRLP2DWorld *w, const char *rel) {
    char path[PRLP2D_PATH];
    char line[256];
    char tmp[256];
    char tok[PRLP2D_MAX_TOK][PRLP2D_NAME];
    FILE *f;
    int n;
    prlp2d_path_join(w, rel, path);
    f = fopen(path, "r");
    if (f == NULL) return;
    while (fgets(line, sizeof(line), f) != NULL) {
        prlp2d_trim(line);
        if (line[0] == '\0' || line[0] == '#') continue;
        prlp2d_strlcpy(tmp, line, 256);
        n = prlp2d_split(tmp, tok);
        if (n <= 0) continue;
        if (strcmp(tok[0], "room") == 0 && n >= 4) {
            (void)gpss89_set_scene_screen_size(&w->display.gameplay, atoi(tok[2]), atoi(tok[3]));
            (void)gpss89_apply(&w->display.gameplay);
        } else if (strcmp(tok[0], "instance") == 0 && n >= 4) {
            prlp2d_spawn(w, tok[1], (float)atof(tok[2]), (float)atof(tok[3]));
        } else if (strcmp(tok[0], "solid") == 0 && n >= 7) {
            prlp2d_spawn_solid(w, tok[2], (float)atof(tok[3]), (float)atof(tok[4]), (float)atof(tok[5]), (float)atof(tok[6]));
        }
    }
    fclose(f);
}

static void prlp2d_fpi_add_token(char arr[8][PRLP2D_NAME], int *count, const char *s) {
    if (*count < 8) {
        prlp2d_strlcpy(arr[*count], s, PRLP2D_NAME);
        (*count)++;
    }
}

static void prlp2d_load_fpi(PRLP2DWorld *w, const char *rel) {
    char path[PRLP2D_PATH];
    char line[256];
    char *p1;
    char *p2;
    char *c;
    char *a;
    char *tok;
    PRLP2DFpiRule *r;
    FILE *f;
    prlp2d_path_join(w, rel, path);
    if (w->fpi_ctx != NULL) {
        fpi_destroy(w->fpi_ctx);
        w->fpi_ctx = NULL;
        w->fpi_official_ready = 0;
    }
    w->fpi_ctx = fpi_create();
    if (w->fpi_ctx != NULL && fpi_load_script(w->fpi_ctx, path) == 0) {
        w->fpi_ids.cond_state = fpi_get_cond_id(w->fpi_ctx, "state");
        w->fpi_ids.cond_timergreater = fpi_get_cond_id(w->fpi_ctx, "timergreater");
        w->fpi_ids.cond_healthless = fpi_get_cond_id(w->fpi_ctx, "healthless");
        w->fpi_ids.cond_wallright = fpi_get_cond_id(w->fpi_ctx, "wallright");
        w->fpi_ids.cond_wallleft = fpi_get_cond_id(w->fpi_ctx, "wallleft");
        w->fpi_ids.cond_plrdistwithin = fpi_get_cond_id(w->fpi_ctx, "plrdistwithin");
        w->fpi_ids.act_timerstart = fpi_get_act_id(w->fpi_ctx, "timerstart");
        w->fpi_ids.act_state = fpi_get_act_id(w->fpi_ctx, "state");
        w->fpi_ids.act_faceleft = fpi_get_act_id(w->fpi_ctx, "faceleft");
        w->fpi_ids.act_faceright = fpi_get_act_id(w->fpi_ctx, "faceright");
        w->fpi_ids.act_rotatetoplr = fpi_get_act_id(w->fpi_ctx, "rotatetoplr");
        w->fpi_ids.act_movefore = fpi_get_act_id(w->fpi_ctx, "movefore");
        w->fpi_ids.act_shootplr = fpi_get_act_id(w->fpi_ctx, "shootplr");
        w->fpi_ids.act_destroy = fpi_get_act_id(w->fpi_ctx, "destroy");
        w->fpi_official_ready = 1;
        return;
    }
    f = fopen(path, "r");
    if (f == NULL) return;
    while (fgets(line, sizeof(line), f) != NULL) {
        prlp2d_trim(line);
        if (line[0] != ':') continue;
        if (w->fpi_count >= PRLP2D_MAX_FPI_RULES) break;
        p1 = line + 1;
        p2 = strchr(p1, ':');
        if (p2 == NULL) continue;
        *p2 = '\0';
        c = p1;
        a = p2 + 1;
        r = &w->fpi[w->fpi_count++];
        memset(r, 0, sizeof(*r));
        r->used = 1;
        tok = strtok(c, ",");
        while (tok != NULL) {
            prlp2d_trim(tok);
            if (tok[0] != '\0') prlp2d_fpi_add_token(r->conds, &r->cond_count, tok);
            tok = strtok(NULL, ",");
        }
        tok = strtok(a, ",");
        while (tok != NULL) {
            prlp2d_trim(tok);
            if (tok[0] != '\0') prlp2d_fpi_add_token(r->acts, &r->act_count, tok);
            tok = strtok(NULL, ",");
        }
    }
    fclose(f);
}

static void prlp2d_load_skyhigh(PRLP2DWorld *w, const char *rel) {
    char path[PRLP2D_PATH];
    char line[256];
    char tmp[256];
    char tok[PRLP2D_MAX_TOK][PRLP2D_NAME];
    FILE *f;
    int n;
    int k;
    prlp2d_path_join(w, rel, path);
    f = fopen(path, "r");
    if (f == NULL) return;
    while (fgets(line, sizeof(line), f) != NULL) {
        prlp2d_trim(line);
        if (line[0] == '\0' || line[0] == '#') continue;
        prlp2d_strlcpy(tmp, line, 256);
        n = prlp2d_split(tmp, tok);
        if (n >= 2) {
            k = prlp2d_key_from_name(tok[0]);
            if (k >= 0) prlp2d_alias_add(w, tok[1], k);
        }
    }
    fclose(f);
}



static void prlp2d_load_camera_script(PRLP2DWorld *w, const char *rel) {
    char path[PRLP2D_PATH];
    char text[4096];
    FILE *f;
    size_t got;
    if (!w || !rel) return;
    prlp2d_path_join(w, rel, path);
    f = fopen(path, "rb");
    if (!f) return;
    got = fread(text, 1U, sizeof(text) - 1U, f);
    fclose(f);
    text[got] = '\0';
    if (prlp2dcf89_load_text(&w->camera_follow, text) &&
        w->camera_follow.viewport_w > 0 && w->camera_follow.viewport_h > 0) {
        (void)gpss89_set_camera_draw_size(&w->display.gameplay,
                                          w->camera_follow.viewport_w,
                                          w->camera_follow.viewport_h);
        (void)gpss89_apply(&w->display.gameplay);
    }
}

static PRLP2DWorld *prlp2d_rpyl_load_world = NULL;

static void prlp2d_rpyl_cmd_load_room(RpylContext *ctx, const char **args, int argc) {
    (void)ctx;
    if (prlp2d_rpyl_load_world != NULL && argc >= 1) prlp2d_load_room(prlp2d_rpyl_load_world, args[0]);
}

static void prlp2d_rpyl_cmd_load_ddsl2(RpylContext *ctx, const char **args, int argc) {
    (void)ctx;
    if (prlp2d_rpyl_load_world != NULL && argc >= 1) prlp2d_load_ddsl2(prlp2d_rpyl_load_world, args[0]);
}

static void prlp2d_rpyl_cmd_load_fpi(RpylContext *ctx, const char **args, int argc) {
    (void)ctx;
    if (prlp2d_rpyl_load_world != NULL && argc >= 1) prlp2d_load_fpi(prlp2d_rpyl_load_world, args[0]);
}

static void prlp2d_rpyl_cmd_load_skyhigh(RpylContext *ctx, const char **args, int argc) {
    (void)ctx;
    if (prlp2d_rpyl_load_world != NULL && argc >= 1) prlp2d_load_skyhigh(prlp2d_rpyl_load_world, args[0]);
}

static void prlp2d_rpyl_cmd_load_camera(RpylContext *ctx, const char **args, int argc) {
    (void)ctx;
    if (prlp2d_rpyl_load_world != NULL && argc >= 1) prlp2d_load_camera_script(prlp2d_rpyl_load_world, args[0]);
}

static void prlp2d_load_main(PRLP2DWorld *w) {
    char path[PRLP2D_PATH];
    char line[256];
    char tmp[256];
    char tok[PRLP2D_MAX_TOK][PRLP2D_NAME];
    FILE *f;
    int n;
    prlp2d_path_join(w, "main.rpy", path);
    if (w->rpyl_ctx != NULL) {
        rpyl_destroy(w->rpyl_ctx);
        w->rpyl_ctx = NULL;
        w->rpyl_official_ready = 0;
    }
    w->rpyl_ctx = rpyl_create();
    if (w->rpyl_ctx != NULL) {
        rpyl_register_command(w->rpyl_ctx, "load_room", prlp2d_rpyl_cmd_load_room);
        rpyl_register_command(w->rpyl_ctx, "load_ddsl2", prlp2d_rpyl_cmd_load_ddsl2);
        rpyl_register_command(w->rpyl_ctx, "load_fpi", prlp2d_rpyl_cmd_load_fpi);
        rpyl_register_command(w->rpyl_ctx, "load_skyhigh", prlp2d_rpyl_cmd_load_skyhigh);
        rpyl_register_command(w->rpyl_ctx, "load_camera", prlp2d_rpyl_cmd_load_camera);
        rpyl_set_start_block(w->rpyl_ctx, "start");
        prlp2d_rpyl_load_world = w;
        if (rpyl_load_file(w->rpyl_ctx, path) && rpyl_run(w->rpyl_ctx, "start") == RPYL_EXEC_DONE) {
            w->rpyl_official_ready = 1;
            prlp2d_rpyl_load_world = NULL;
            return;
        }
        prlp2d_rpyl_load_world = NULL;
    }
    f = fopen(path, "r");
    if (f == NULL) return;
    while (fgets(line, sizeof(line), f) != NULL) {
        prlp2d_trim(line);
        if (line[0] == '\0' || line[0] == '#') continue;
        prlp2d_strlcpy(tmp, line, 256);
        n = prlp2d_split(tmp, tok);
        if (n <= 0) continue;
        if (strcmp(tok[0], "load_room") == 0 && n >= 2) prlp2d_load_room(w, tok[1]);
        else if (strcmp(tok[0], "load_ddsl2") == 0 && n >= 2) prlp2d_load_ddsl2(w, tok[1]);
        else if (strcmp(tok[0], "load_fpi") == 0 && n >= 2) prlp2d_load_fpi(w, tok[1]);
        else if (strcmp(tok[0], "load_skyhigh") == 0 && n >= 2) prlp2d_load_skyhigh(w, tok[1]);
    }
    fclose(f);
}

static void prlp2d_entity_sync_transform(PRLP2DEntity *e) {
    gx2_transform2d_set_position(&e->transform, e->x, e->y);
}

static int prlp2d_overlap(PRLP2DEntity *a, PRLP2DEntity *b) {
    if (!a->active || !b->active) return 0;
    if (a->x + a->w <= b->x) return 0;
    if (a->x >= b->x + b->w) return 0;
    if (a->y + a->h <= b->y) return 0;
    if (a->y >= b->y + b->h) return 0;
    return 1;
}

static void prlp2d_probe_walls(PRLP2DWorld *w, PRLP2DEntity *e) {
    int i;
    PRLP2DEntity probe;
    e->on_ground = 0;
    e->wall_left = 0;
    e->wall_right = 0;
    probe = *e;
    probe.y = e->y + 1.0f;
    for (i = 0; i < PRLP2D_MAX_ENT; i++) {
        if (w->ent[i].active && w->ent[i].kind == PRLP2D_KIND_SOLID && prlp2d_overlap(&probe, &w->ent[i])) e->on_ground = 1;
    }
    probe = *e;
    probe.x = e->x - 1.0f;
    for (i = 0; i < PRLP2D_MAX_ENT; i++) {
        if (w->ent[i].active && w->ent[i].kind == PRLP2D_KIND_SOLID && prlp2d_overlap(&probe, &w->ent[i])) e->wall_left = 1;
    }
    probe = *e;
    probe.x = e->x + 1.0f;
    for (i = 0; i < PRLP2D_MAX_ENT; i++) {
        if (w->ent[i].active && w->ent[i].kind == PRLP2D_KIND_SOLID && prlp2d_overlap(&probe, &w->ent[i])) e->wall_right = 1;
    }
}

static void prlp2d_resolve_x(PRLP2DWorld *w, PRLP2DEntity *e) {
    int i;
    PRLP2DEntity *s;
    for (i = 0; i < PRLP2D_MAX_ENT; i++) {
        s = &w->ent[i];
        if (s->active && s->kind == PRLP2D_KIND_SOLID && prlp2d_overlap(e, s)) {
            if (e->vx > 0.0f) e->x = s->x - e->w;
            else if (e->vx < 0.0f) e->x = s->x + s->w;
            e->vx = 0.0f;
        }
    }
}

static void prlp2d_resolve_y(PRLP2DWorld *w, PRLP2DEntity *e) {
    int i;
    PRLP2DEntity *s;
    for (i = 0; i < PRLP2D_MAX_ENT; i++) {
        s = &w->ent[i];
        if (s->active && s->kind == PRLP2D_KIND_SOLID && prlp2d_overlap(e, s)) {
            if (e->vy > 0.0f) {
                e->y = s->y - e->h;
                e->on_ground = 1;
            } else if (e->vy < 0.0f) {
                e->y = s->y + s->h;
            }
            e->vy = 0.0f;
        }
    }
}

static void prlp2d_spawn_buster_projectile_ex(PRLP2DWorld *w, PRLP2DEntity *owner, int type, int force_release) {
    PRLP2DEntity *p;
    PRLP2DProfile *ap;
    float pw;
    float ph;
    float px;
    float py;
    int damage_mul;
    ap = &w->actor_profile;
    /* Normal press-fire obeys cooldown. Release-fire is intentionally forced:
       a charged buster must come out on key_release according to charge tier,
       even if an earlier lemon set shoot_cd. */
    if (!force_release && owner->shoot_cd > 0) return;
    if (type < 1 || type > 3) type = 1;
    pw = ap->buster_small_w;
    ph = ap->buster_small_h;
    damage_mul = 1;
    if (type == 2) { pw = ap->buster_medium_w; ph = ap->buster_medium_h; damage_mul = 2; }
    if (type == 3) { pw = ap->buster_big_w; ph = ap->buster_big_h; damage_mul = 4; }
    px = owner->x + (owner->facing > 0 ? owner->w + 2.0f : -pw - 2.0f);
    py = owner->y + (owner->h * 0.5f) - (ph * 0.5f);
    p = prlp2d_spawn(w, "projectile", px, py);
    if (p != NULL) {
        p->kind = PRLP2D_KIND_PROJECTILE;
        p->w = pw;
        p->h = ph;
        p->projectile_type = type;
        p->vx = (float)owner->facing * ap->shoot_speed;
        p->vy = 0.0f;
        p->owner = owner->id;
        p->lifetime = w->projectile_profile.projectile_lifetime;
        p->damage = w->projectile_profile.projectile_damage * damage_mul;
        prlp2d_entity_sync_transform(p);
        w->projectiles_spawned++;
        if (owner->control && type >= 1 && type <= 3) w->buster_spawned[type]++;
        owner->shoot_cd = ap->shoot_cooldown;
    }
}

static void prlp2d_spawn_buster_projectile(PRLP2DWorld *w, PRLP2DEntity *owner, int type) {
    prlp2d_spawn_buster_projectile_ex(w, owner, type, 0);
}

static void prlp2d_spawn_buster_projectile_release(PRLP2DWorld *w, PRLP2DEntity *owner, int type) {
    prlp2d_spawn_buster_projectile_ex(w, owner, type, 1);
}

static void prlp2d_spawn_projectile(PRLP2DWorld *w, PRLP2DEntity *owner) {
    prlp2d_spawn_buster_projectile(w, owner, 1);
}

static void prlp2d_switch_actor(PRLP2DWorld *w);
static int prlp2d_word_condition_eval(PRLP2DWorld *w, PRLP2DEntity *e, PRLP2DDdslCond *c);
static void prlp2d_word_action_exec(PRLP2DWorld *w, PRLP2DEntity *e, PRLP2DDdslRule *r);

static int prlp2d_actor_var_i(PRLP2DEntity *e, const char *name) {
    if (strcmp(name, "ISOnFloor") == 0 || strcmp(name, "on_ground") == 0 || strcmp(name, "is_on_floor") == 0) return e->on_ground;
    if (strcmp(name, "ISOffFloor") == 0 || strcmp(name, "off_ground") == 0) return !e->on_ground;
    if (strcmp(name, "ISonWall") == 0 || strcmp(name, "is_by_wall") == 0) return e->wall_left || e->wall_right;
    if (strcmp(name, "ISonLeftWall") == 0 || strcmp(name, "wall_left") == 0) return e->wall_left;
    if (strcmp(name, "ISonRightWall") == 0 || strcmp(name, "wall_right") == 0) return e->wall_right;
    if (strcmp(name, "ISWallSliding") == 0 || strcmp(name, "is_wallsliding") == 0 || strcmp(name, "wallsliding") == 0) return e->is_wallsliding;
    if (strcmp(name, "moving") == 0) return (e->vx > 0.05f || e->vx < -0.05f);
    if (strcmp(name, "not_moving") == 0) return !(e->vx > 0.05f || e->vx < -0.05f);
    return 0;
}

static float prlp2d_actor_var_f(PRLP2DEntity *e, const char *name) {
    if (strcmp(name, "vx") == 0 || strcmp(name, "hspeed") == 0) return e->vx;
    if (strcmp(name, "vy") == 0 || strcmp(name, "vspeed") == 0) return e->vy;
    if (strcmp(name, "x") == 0) return e->x;
    if (strcmp(name, "y") == 0) return e->y;
    if (strcmp(name, "hp") == 0) return (float)e->hp;
    if (strcmp(name, "max_hp") == 0) return (float)e->max_hp;
    if (strcmp(name, "buster_charge_frames") == 0 || strcmp(name, "charge_frames") == 0) return (float)e->buster_charge_frames;
    if (strcmp(name, "buster_charge_seconds") == 0 || strcmp(name, "charge_seconds") == 0) return (float)e->buster_charge_frames / 60.0f;
    return (float)prlp2d_actor_var_i(e, name);
}


/*
 * DDSL2/DSL shared vocabulary modules.
 * Kept as include-units so they can see PRLP2DWorld/PRLP2DEntity without turning the
 * runner into a public header yet. They are modules by responsibility:
 *   - word_conditions: input/collision/world/time words
 *   - word_actions: generic engine verbs
 */
#include "word_conditions.c"

static int prlp2d_ddsl_cond_ok(PRLP2DWorld *w, PRLP2DEntity *e, PRLP2DDdslCond *c) {
    return prlp2d_word_condition_eval(w, e, c);
}

static void prlp2d_actor_apply_accel(PRLP2DWorld *w, PRLP2DEntity *e, float dir) {
    PRLP2DProfile *p;
    float accel;
    p = &w->actor_profile;
    e->facing = dir < 0.0f ? -1 : 1;
    accel = e->on_ground ? p->accel_ground : p->accel_air;
    e->vx += accel * dir;
    if (e->vx > p->max_run) e->vx = p->max_run;
    if (e->vx < -p->max_run) e->vx = -p->max_run;
}

static void prlp2d_actor_apply_friction_ground(PRLP2DWorld *w, PRLP2DEntity *e) {
    PRLP2DProfile *p;
    p = &w->actor_profile;
    if (!p->use_friction_ground || !e->on_ground) return;
    if (e->vx > 0.0f) { e->vx -= p->friction_ground; if (e->vx < 0.0f) e->vx = 0.0f; }
    else if (e->vx < 0.0f) { e->vx += p->friction_ground; if (e->vx > 0.0f) e->vx = 0.0f; }
}

static void prlp2d_actor_apply_friction_air(PRLP2DWorld *w, PRLP2DEntity *e) {
    PRLP2DProfile *p;
    p = &w->actor_profile;
    if (!p->use_friction_air || e->on_ground) return;
    e->vx *= (1.0f - p->friction_air);
}

static void prlp2d_actor_apply_gravity(PRLP2DWorld *w, PRLP2DEntity *e) {
    PRLP2DProfile *p;
    p = &w->actor_profile;
    if (!p->use_gravity || e->on_ground) return;
    e->vy += p->gravity;
    if (e->vy > p->max_fall) e->vy = p->max_fall;
}

static void prlp2d_actor_apply_jump(PRLP2DWorld *w, PRLP2DEntity *e) {
    PRLP2DProfile *p;
    p = &w->actor_profile;
    if (e->on_ground) {
        e->vy = p->jump_speed;
        e->on_ground = 0;
    }
}

static void prlp2d_actor_apply_wall_jump(PRLP2DWorld *w, PRLP2DEntity *e) {
    PRLP2DProfile *p;
    p = &w->actor_profile;
    /* Not a genre guard: wall_jump is a generic verb, but it requires the
       script-authored derived state ISWallSliding. Touching a wall alone is
       intentionally insufficient. */
    if (!p->use_wall_jump || e->on_ground || !e->is_wallsliding) return;
    if (e->wall_left) { e->vx = p->wall_jump_x; e->facing = 1; e->vy = p->wall_jump_y; }
    else if (e->wall_right) { e->vx = -p->wall_jump_x; e->facing = -1; e->vy = p->wall_jump_y; }
    e->is_wallsliding = 0;
}

static void prlp2d_actor_mark_wallslide(PRLP2DWorld *w, PRLP2DEntity *e) {
    (void)w;
    e->is_wallsliding = 1;
}

static void prlp2d_actor_apply_wall_slide(PRLP2DWorld *w, PRLP2DEntity *e) {
    PRLP2DProfile *p;
    p = &w->actor_profile;
    if (p->use_wall_slide && !e->on_ground && (e->wall_left || e->wall_right) && e->vy > p->wall_slide_speed) e->vy = p->wall_slide_speed;
}

static void prlp2d_actor_apply_dash(PRLP2DWorld *w, PRLP2DEntity *e) {
    PRLP2DProfile *p;
    p = &w->actor_profile;
    if (!p->use_dash) return;
    e->dash_left = p->dash_frames;
}

static void prlp2d_actor_tick_dash(PRLP2DWorld *w, PRLP2DEntity *e) {
    PRLP2DProfile *p;
    p = &w->actor_profile;
    if (e->dash_left > 0) {
        e->vx = (float)e->facing * p->dash_speed;
        e->dash_left--;
    }
}

#include "word_actions.c"

static void prlp2d_ddsl_action(PRLP2DWorld *w, PRLP2DEntity *e, PRLP2DDdslRule *r) {
    prlp2d_word_action_exec(w, e, r);
}


static int prlp2d_ddsl_emit_action(void *user, const char *key_norm, ddsl_value value) {
    PRLP2DWorld *w;
    PRLP2DDdslRule r;
    char valbuf[64];
    w = (PRLP2DWorld *)user;
    if (w == NULL || w->ddsl_emit_entity == NULL || key_norm == NULL) return 1;
    memset(&r, 0, sizeof(r));
    r.used = 1;
    prlp2d_strlcpy(r.action, key_norm, PRLP2D_NAME);
    ddsl_value_to_cstr(value, valbuf, sizeof(valbuf));
    if (strcmp(key_norm, "shoot") == 0) prlp2d_strlcpy(r.arg1, "projectile", PRLP2D_NAME);
    else {
        char *sep;
        sep = strchr(valbuf, '|');
        if (sep != NULL) {
            *sep = '\0';
            prlp2d_strlcpy(r.arg1, valbuf, PRLP2D_NAME);
            prlp2d_strlcpy(r.arg2, sep + 1, PRLP2D_NAME);
        } else prlp2d_strlcpy(r.arg1, valbuf, PRLP2D_NAME);
    }
    prlp2d_word_action_exec(w, w->ddsl_emit_entity, &r);
    w->ddsl_emit_count++;
    return 1;
}

static void prlp2d_ddsl_store_i(PRLP2DWorld *w, const char *key, int v) {
    char buf[16];
    PRLP2D_SNPRINTF(buf, sizeof(buf), "%d", v);
    ddsl_store_set(&w->ddsl_store_obj, key, buf);
}

static void prlp2d_ddsl_store_f(PRLP2DWorld *w, const char *key, float v) {
    char buf[32];
    PRLP2D_SNPRINTF(buf, sizeof(buf), "%.4f", (double)v);
    ddsl_store_set(&w->ddsl_store_obj, key, buf);
}

static void prlp2d_ddsl_prepare_store(PRLP2DWorld *w, PRLP2DEntity *e, PRLP2DDdslRule *active_rule) {
    int j;
    char key[96];
    ddsl_store_clear(&w->ddsl_store_obj);
    prlp2d_ddsl_store_i(w, "ISOnFloor", prlp2d_word_bool_condition(w, e, "ISOnFloor"));
    prlp2d_ddsl_store_i(w, "ISOffFloor", !prlp2d_word_bool_condition(w, e, "ISOnFloor"));
    prlp2d_ddsl_store_i(w, "ISonWall", prlp2d_word_bool_condition(w, e, "ISonWall"));
    prlp2d_ddsl_store_i(w, "ISonLeftWall", prlp2d_word_bool_condition(w, e, "ISonLeftWall"));
    prlp2d_ddsl_store_i(w, "ISonRightWall", prlp2d_word_bool_condition(w, e, "ISonRightWall"));
    prlp2d_ddsl_store_i(w, "ISWallSliding", prlp2d_word_bool_condition(w, e, "ISWallSliding"));
    prlp2d_ddsl_store_i(w, "is_wallsliding", prlp2d_word_bool_condition(w, e, "ISWallSliding"));
    prlp2d_ddsl_store_i(w, "wallsliding", prlp2d_word_bool_condition(w, e, "ISWallSliding"));
    prlp2d_ddsl_store_i(w, "on_ground", prlp2d_word_bool_condition(w, e, "ISOnFloor"));
    prlp2d_ddsl_store_i(w, "off_ground", !prlp2d_word_bool_condition(w, e, "ISOnFloor"));
    prlp2d_ddsl_store_i(w, "wall_left", prlp2d_word_bool_condition(w, e, "ISonLeftWall"));
    prlp2d_ddsl_store_i(w, "wall_right", prlp2d_word_bool_condition(w, e, "ISonRightWall"));
    prlp2d_ddsl_store_i(w, "is_by_wall", prlp2d_word_bool_condition(w, e, "ISonWall"));
    prlp2d_ddsl_store_i(w, "moving", (e->vx > 0.05f || e->vx < -0.05f));
    prlp2d_ddsl_store_i(w, "not_moving", !(e->vx > 0.05f || e->vx < -0.05f));
    prlp2d_ddsl_store_i(w, "no_horizontal_input", !prlp2d_alias_down(w, "walkleft") && !prlp2d_alias_down(w, "walkright"));
    prlp2d_ddsl_store_i(w, "horizontal_input", prlp2d_alias_down(w, "walkleft") || prlp2d_alias_down(w, "walkright"));
    prlp2d_ddsl_store_f(w, "vx", e->vx);
    prlp2d_ddsl_store_f(w, "vy", e->vy);
    prlp2d_ddsl_store_f(w, "x", e->x);
    prlp2d_ddsl_store_f(w, "y", e->y);
    prlp2d_ddsl_store_i(w, "hp", e->hp);
    prlp2d_ddsl_store_i(w, "frame", w->frames);
    prlp2d_ddsl_store_i(w, "buster_charge_frames", e->buster_charge_frames);
    prlp2d_ddsl_store_i(w, "charge_frames", e->buster_charge_frames);
    prlp2d_ddsl_store_f(w, "buster_charge_seconds", (float)e->buster_charge_frames / 60.0f);
    prlp2d_ddsl_store_f(w, "charge_seconds", (float)e->buster_charge_frames / 60.0f);
    if (active_rule != NULL && active_rule->used) {
        for (j = 0; j < active_rule->cond_count; j++) {
            prlp2d_ddsl_condition_key(&active_rule->cond[j], key, sizeof(key));
            prlp2d_ddsl_store_i(w, key, prlp2d_word_condition_eval(w, e, &active_rule->cond[j]));
        }
    }
}

static void prlp2d_ddsl_run_official(PRLP2DWorld *w, PRLP2DEntity *e) {
    ddsl_error err;
    int i;
    if (!w->ddsl_official_ready) return;
    w->ddsl_emit_entity = e;
    ddsl_runtime_set_emit(&w->ddsl_runtime_obj, prlp2d_ddsl_emit_action, w);
    for (i = 0; i < w->ddsl_count; i++) {
        if (!w->ddsl[i].used || w->ddsl[i].official_ast == NULL) continue;
        prlp2d_ddsl_prepare_store(w, e, &w->ddsl[i]);
        ddsl_error_clear(&err);
        (void)ddsl_runtime_run(&w->ddsl_runtime_obj, w->ddsl[i].official_ast, &err);
    }
    w->ddsl_emit_entity = NULL;
}

static void prlp2d_entity_move_by_gx2d(PRLP2DWorld *w, PRLP2DEntity *e, float dx, float dy) {
    (void)w;
    gx2_transform2d_move(&e->transform, dx, dy);
    e->x = (float)e->transform.tx;
    e->y = (float)e->transform.ty;
    w->gx2d_action_writes++;
}

static void prlp2d_step_actor(PRLP2DWorld *w, PRLP2DEntity *e) {
    int i;
    int j;
    int ok;
    prlp2d_probe_walls(w, e);
    /* Derived wallslide state is rebuilt by DDSL2 rules every frame. */
    e->is_wallsliding = 0;
    if (w->ddsl_official_ready) {
        prlp2d_ddsl_run_official(w, e);
    } else {
        for (i = 0; i < w->ddsl_count; i++) {
            if (!w->ddsl[i].used) continue;
            ok = 1;
            for (j = 0; j < w->ddsl[i].cond_count; j++) {
                if (!prlp2d_ddsl_cond_ok(w, e, &w->ddsl[i].cond[j])) { ok = 0; break; }
            }
            if (ok) prlp2d_ddsl_action(w, e, &w->ddsl[i]);
        }
    }
    if (e->shoot_cd > 0) e->shoot_cd--;
    prlp2d_entity_move_by_gx2d(w, e, e->vx, 0.0f);
    prlp2d_resolve_x(w, e);
    prlp2d_entity_sync_transform(e);
    prlp2d_entity_move_by_gx2d(w, e, 0.0f, e->vy);
    e->on_ground = 0;
    prlp2d_resolve_y(w, e);
    prlp2d_entity_sync_transform(e);
    prlp2d_probe_walls(w, e);
}

static void prlp2d_switch_actor(PRLP2DWorld *w) {
    int i;
    int start;
    start = w->active_actor;
    if (start < 0) return;
    for (i = 1; i < PRLP2D_MAX_ENT; i++) {
        int idx;
        idx = (start + i) % PRLP2D_MAX_ENT;
        if (w->ent[idx].active && w->ent[idx].kind == PRLP2D_KIND_ACTOR) {
            w->active_actor = idx;
            break;
        }
    }
}

static int prlp2d_fpi_cond(PRLP2DWorld *w, PRLP2DEntity *e, const char *c) {
    PRLP2DEntity *p;
    float dx;
    float dy;
    float dist;
    int v;
    if (strncmp(c, "state=", 6) == 0) return e->fpi_state == atoi(c + 6);
    if (strncmp(c, "timergreater=", 13) == 0) return e->fpi_timer > atoi(c + 13);
    if (strncmp(c, "healthless=", 11) == 0) return e->hp < atoi(c + 11);
    if (strncmp(c, "wallright=", 10) == 0) {
        v = atoi(c + 10);
        return e->wall_right == v;
    }
    if (strncmp(c, "wallleft=", 9) == 0) {
        v = atoi(c + 9);
        return e->wall_left == v;
    }
    if (strncmp(c, "plrdistwithin=", 14) == 0 && w->active_actor >= 0) {
        p = &w->ent[w->active_actor];
        dx = (p->x + p->w * 0.5f) - (e->x + e->w * 0.5f);
        dy = (p->y + p->h * 0.5f) - (e->y + e->h * 0.5f);
        dist = (float)sqrt((double)(dx * dx + dy * dy));
        return dist <= (float)atof(c + 14);
    }
    return 1;
}

static void prlp2d_fpi_act(PRLP2DWorld *w, PRLP2DEntity *e, const char *a) {
    if (strcmp(a, "timerstart") == 0) e->fpi_timer = 0;
    else if (strncmp(a, "state=", 6) == 0) e->fpi_state = atoi(a + 6);
    else if (strcmp(a, "faceleft") == 0) e->facing = -1;
    else if (strcmp(a, "faceright") == 0) e->facing = 1;
    else if (strcmp(a, "rotatetoplr") == 0 && w->active_actor >= 0) {
        if (w->ent[w->active_actor].x < e->x) e->facing = -1;
        else e->facing = 1;
    } else if (strncmp(a, "movefore=", 9) == 0) {
        e->vx = (float)e->facing * (float)atof(a + 9);
    } else if (strncmp(a, "shootplr=", 9) == 0) {
        prlp2d_spawn_projectile(w, e);
    } else if (strcmp(a, "destroy") == 0) prlp2d_entity_deactivate(w, e);
}


typedef struct PRLP2DFpiTickCtx {
    PRLP2DWorld *w;
    PRLP2DEntity *e;
} PRLP2DFpiTickCtx;

static int prlp2d_fpi_value_int(const FPI_Value *v, int fallback) {
    if (v == NULL || !v->has) return fallback;
    if (v->is_int) return v->i;
    if (v->s[0] != '\0') return atoi(v->s);
    return fallback;
}

static int prlp2d_fpi_eval_official(void *user, int cond_id, const FPI_Value *v) {
    PRLP2DFpiTickCtx *ctx;
    PRLP2DWorld *w;
    PRLP2DEntity *e;
    PRLP2DEntity *p;
    float dx;
    float dy;
    float dist;
    int val;
    ctx = (PRLP2DFpiTickCtx *)user;
    if (ctx == NULL) return 0;
    w = ctx->w;
    e = ctx->e;
    if (w == NULL || e == NULL) return 0;
    val = prlp2d_fpi_value_int(v, 0);
    if (cond_id == w->fpi_ids.cond_state) return e->fpi_state == val;
    if (cond_id == w->fpi_ids.cond_timergreater) return e->fpi_timer > val;
    if (cond_id == w->fpi_ids.cond_healthless) return e->hp < val;
    if (cond_id == w->fpi_ids.cond_wallright) return e->wall_right == val;
    if (cond_id == w->fpi_ids.cond_wallleft) return e->wall_left == val;
    if (cond_id == w->fpi_ids.cond_plrdistwithin && w->active_actor >= 0) {
        p = &w->ent[w->active_actor];
        dx = (p->x + p->w * 0.5f) - (e->x + e->w * 0.5f);
        dy = (p->y + p->h * 0.5f) - (e->y + e->h * 0.5f);
        dist = (float)sqrt((double)(dx * dx + dy * dy));
        return dist <= (float)val;
    }
    return 0;
}

static void prlp2d_fpi_exec_official(void *user, int act_id, const FPI_Value *v) {
    PRLP2DFpiTickCtx *ctx;
    PRLP2DWorld *w;
    PRLP2DEntity *e;
    int val;
    ctx = (PRLP2DFpiTickCtx *)user;
    if (ctx == NULL) return;
    w = ctx->w;
    e = ctx->e;
    if (w == NULL || e == NULL) return;
    val = prlp2d_fpi_value_int(v, 0);
    if (act_id == w->fpi_ids.act_timerstart) e->fpi_timer = 0;
    else if (act_id == w->fpi_ids.act_state) e->fpi_state = val;
    else if (act_id == w->fpi_ids.act_faceleft) e->facing = -1;
    else if (act_id == w->fpi_ids.act_faceright) e->facing = 1;
    else if (act_id == w->fpi_ids.act_rotatetoplr && w->active_actor >= 0) {
        if (w->ent[w->active_actor].x < e->x) e->facing = -1;
        else e->facing = 1;
    } else if (act_id == w->fpi_ids.act_movefore) {
        e->vx = (float)e->facing * (float)val;
    } else if (act_id == w->fpi_ids.act_shootplr) {
        prlp2d_spawn_projectile(w, e);
    } else if (act_id == w->fpi_ids.act_destroy) prlp2d_entity_deactivate(w, e);
}

static void prlp2d_step_fpi(PRLP2DWorld *w, PRLP2DEntity *e) {
    int i;
    int j;
    int ok;
    e->fpi_timer++;
    prlp2d_probe_walls(w, e);
    if (w->fpi_official_ready && w->fpi_ctx != NULL) {
        PRLP2DFpiTickCtx ctx;
        FPI_RunOptions opt;
        ctx.w = w;
        ctx.e = e;
        opt.stop_on_first_match = 0;
        opt.exec_mode = FPI_EXEC_SEQUENTIAL_IMMEDIATE;
        w->fpi_official_ticks += fpi_tick_ex(w->fpi_ctx, &ctx, prlp2d_fpi_eval_official, prlp2d_fpi_exec_official, &opt);
        return;
    }
    for (i = 0; i < w->fpi_count; i++) {
        ok = 1;
        for (j = 0; j < w->fpi[i].cond_count; j++) {
            if (!prlp2d_fpi_cond(w, e, w->fpi[i].conds[j])) {
                ok = 0;
                break;
            }
        }
        if (ok) {
            for (j = 0; j < w->fpi[i].act_count; j++) prlp2d_fpi_act(w, e, w->fpi[i].acts[j]);
        }
    }
    e->x += e->vx;
    prlp2d_resolve_x(w, e);
    e->vx = 0.0f;
}

static void prlp2d_step_projectiles(PRLP2DWorld *w) {
    int i;
    int j;
    PRLP2DEntity *p;
    PRLP2DEntity *e;
    for (i = 0; i < PRLP2D_MAX_ENT; i++) {
        p = &w->ent[i];
        if (!p->active || p->kind != PRLP2D_KIND_PROJECTILE) continue;
        p->age++;
        p->x += p->vx;
        p->y += p->vy;
        if (p->age > p->lifetime || p->x < w->projectile_profile.kill_l || p->y < w->projectile_profile.kill_t || p->x > w->projectile_profile.kill_r || p->y > w->projectile_profile.kill_b) {
            prlp2d_entity_deactivate(w, p);
            continue;
        }
        for (j = 0; j < PRLP2D_MAX_ENT; j++) {
            e = &w->ent[j];
            if (!e->active) continue;
            if (e->id == p->owner) continue;
            if (e->kind == PRLP2D_KIND_SOLID && prlp2d_overlap(p, e)) {
                prlp2d_entity_deactivate(w, p);
                break;
            }
            if ((e->kind == PRLP2D_KIND_ENEMY || e->kind == PRLP2D_KIND_ACTOR) && prlp2d_overlap(p, e)) {
                e->hp -= p->damage;
                prlp2d_entity_deactivate(w, p);
                w->projectile_hits++;
                if (e->hp <= 0 && e->kind == PRLP2D_KIND_ENEMY) prlp2d_entity_deactivate(w, e);
                break;
            }
        }
    }
}

static void prlp2d_step_pickups(PRLP2DWorld *w) {
    int i;
    PRLP2DEntity *a;
    PRLP2DEntity *p;
    if (w->active_actor < 0) return;
    a = &w->ent[w->active_actor];
    for (i = 0; i < PRLP2D_MAX_ENT; i++) {
        p = &w->ent[i];
        if (p->active && p->kind == PRLP2D_KIND_PICKUP && prlp2d_overlap(a, p)) {
            if (p->pickup_type == PRLP2D_PICK_HEAL) {
                a->hp += p->pickup_amount;
                if (a->hp > a->max_hp) a->hp = a->max_hp;
            } else if (p->pickup_type == PRLP2D_PICK_HEART) {
                a->max_hp += p->pickup_amount;
                a->hp = a->max_hp;
            }
            prlp2d_entity_deactivate(w, p);
            w->pickups_taken++;
        }
    }
}

static void prlp2d_step_world(PRLP2DWorld *w, int scripted, int frame) {
    double t0;
    double t1;
    int i;
    t0 = prlp2d_now();
    if (scripted) prlp2d_input_scripted(w, frame);
    else prlp2d_input_poll_live(w);
    t1 = prlp2d_now();
    w->prof[PRLP2D_PROF_INPUT] += t1 - t0;

    t0 = prlp2d_now();
    /* DDSL2 rule dispatch happens inside actor step; this slot measures non-actor script dispatch later. */
    t1 = prlp2d_now();
    w->prof[PRLP2D_PROF_SCRIPT] += t1 - t0;

    t0 = prlp2d_now();
    for (i = 0; i < PRLP2D_MAX_ENT; i++) {
        if (w->ent[i].active && w->ent[i].kind == PRLP2D_KIND_ENEMY) prlp2d_step_fpi(w, &w->ent[i]);
    }
    t1 = prlp2d_now();
    w->prof[PRLP2D_PROF_AI] += t1 - t0;

    t0 = prlp2d_now();
    if (w->active_actor >= 0 && w->ent[w->active_actor].active) prlp2d_step_actor(w, &w->ent[w->active_actor]);
    t1 = prlp2d_now();
    w->prof[PRLP2D_PROF_PHYS] += t1 - t0;

    t0 = prlp2d_now();
    /* Collision is already performed in movement. This slot remains separate for future narrowphase libs. */
    t1 = prlp2d_now();
    w->prof[PRLP2D_PROF_COLLISION] += t1 - t0;

    t0 = prlp2d_now();
    prlp2d_step_projectiles(w);
    t1 = prlp2d_now();
    w->prof[PRLP2D_PROF_PROJECTILES] += t1 - t0;

    t0 = prlp2d_now();
    prlp2d_step_pickups(w);
    t1 = prlp2d_now();
    w->prof[PRLP2D_PROF_PICKUPS] += t1 - t0;

    t0 = prlp2d_now();
    if (w->camera_follow.enabled && w->camera_follow.target_active_player &&
        w->active_actor >= 0 && w->active_actor < PRLP2D_MAX_ENT && w->ent[w->active_actor].active) {
        PRLP2DEntity *ca;
        int cx;
        int cy;
        int tx;
        int ty;
        ca = &w->ent[w->active_actor];
        cx = w->display.gameplay.config.camera_x;
        cy = w->display.gameplay.config.camera_y;
        tx = (int)(ca->x + ca->w / 2.0f);
        ty = (int)(ca->y + ca->h / 2.0f);
        prlp2dcf89_step(&w->camera_follow, tx, ty, ca->facing,
                    w->display.gameplay.config.camera_draw_width,
                    w->display.gameplay.config.camera_draw_height, &cx, &cy);
        (void)gpss89_set_camera_position(&w->display.gameplay, cx, cy);
        (void)gpss89_apply(&w->display.gameplay);
    }
    t1 = prlp2d_now();
    w->prof[PRLP2D_PROF_CAMERA] += t1 - t0;
    prlp2d_input_next_frame(&w->input);
    if (prlp2d_audio89_ready()) {
        PRLP2DAudioStack89 *as;
        unsigned int service_frames;
        as = prlp2d_audio89_state();
        service_frames = as->config.sample_rate > 0 ? (unsigned int)as->config.sample_rate / 60U : 800U;
        if (service_frames < 1U) service_frames = 1U;
        prlp2d_audio89_service(service_frames);
    }
    w->frames++;
}

static void prlp2d_rect(PRLP2DWorld *w, int x, int y, int ww, int hh, unsigned int c) {
    int ix;
    int iy;
    int x2;
    int y2;
    int rw;
    int rh;
    rw = prlp2d_render_width(w);
    rh = prlp2d_render_height(w);
    x2 = x + ww;
    y2 = y + hh;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x2 > rw) x2 = rw;
    if (y2 > rh) y2 = rh;
    for (iy = y; iy < y2; iy++) {
        for (ix = x; ix < x2; ix++) w->fb[iy * PRLP2D_W + ix] = c;
    }
}

static void prlp2d_clear(PRLP2DWorld *w, unsigned int c) {
    int x;
    int y;
    int rw;
    int rh;
    rw = prlp2d_render_width(w);
    rh = prlp2d_render_height(w);
    for (y = 0; y < rh; ++y) {
        for (x = 0; x < rw; ++x) w->fb[y * PRLP2D_W + x] = c;
    }
}

static int prlp2d_sprite_render_draw(void *user, const SA89_ImageView *view,
                                 sa89_s32 src_x, sa89_s32 src_y,
                                 sa89_s32 src_w, sa89_s32 src_h,
                                 sa89_s32 dst_x, sa89_s32 dst_y,
                                 sa89_u32 flags)
{
    PRLP2DWorld *w;
    int rw;
    int rh;
    int cw;
    int ch;
    int draw_w;
    int draw_h;
    gs89_s32 logical_w;
    gs89_s32 logical_h;
    int ox;
    int oy;
    sa89_s32 sx;
    sa89_s32 sy;
    sa89_s32 dx;
    sa89_s32 dy;
    const sa89_u8 *sp;
    unsigned int dc;
    unsigned int sr;
    unsigned int sg;
    unsigned int sb;
    unsigned int sa;
    unsigned int dr;
    unsigned int dg;
    unsigned int db;
    unsigned int da;
    unsigned int ia;
    unsigned int rr;
    unsigned int rg;
    unsigned int rb;
    unsigned int ra;
    w = (PRLP2DWorld *)user;
    if (w == NULL || view == NULL || view->pixels == NULL || src_w <= 0 || src_h <= 0) return SA89_PROVIDER_ERROR;
    rw = prlp2d_render_width(w);
    rh = prlp2d_render_height(w);
    cw = prlp2d_camera_width(w);
    ch = prlp2d_camera_height(w);
    logical_w = (gs89_s32)src_w;
    logical_h = (gs89_s32)src_h;
    (void)gs89_resolve_size(&w->sprite_draw_scale, (gs89_s32)src_w, (gs89_s32)src_h, &logical_w, &logical_h);
    draw_w = ((int)logical_w * rw + cw / 2) / cw;
    draw_h = ((int)logical_h * rh + ch / 2) / ch;
    if (draw_w < 1) draw_w = 1;
    if (draw_h < 1) draw_h = 1;
    for (oy = 0; oy < draw_h; ++oy) {
        int local_y;
        local_y = (oy * (int)src_h) / draw_h;
        sy = (flags & SA89_DRAW_FLIP_Y) ? (src_y + src_h - 1 - local_y) : (src_y + local_y);
        dy = dst_y + oy;
        if (sy < 0 || dy < 0 || (sa89_u32)sy >= view->height || dy >= rh) continue;
        if (w->sprite_clip_active && (dy < w->sprite_clip_y || dy >= w->sprite_clip_y + w->sprite_clip_h)) continue;
        for (ox = 0; ox < draw_w; ++ox) {
            int local_x;
            local_x = (ox * (int)src_w) / draw_w;
            sx = (flags & SA89_DRAW_FLIP_X) ? (src_x + src_w - 1 - local_x) : (src_x + local_x);
            dx = dst_x + ox;
            if (sx < 0 || dx < 0 || (sa89_u32)sx >= view->width || dx >= rw) continue;
            if (w->sprite_clip_active && (dx < w->sprite_clip_x || dx >= w->sprite_clip_x + w->sprite_clip_w)) continue;
            sp = view->pixels + (sa89_u32)sy * view->stride + (sa89_u32)sx * 4U;
            sr = (unsigned int)sp[0];
            sg = (unsigned int)sp[1];
            sb = (unsigned int)sp[2];
            sa = (unsigned int)sp[3];
            if (sa == 0U) continue;
            dc = w->fb[(int)dy * PRLP2D_W + (int)dx];
            da = (dc >> 24) & 255U;
            dr = (dc >> 16) & 255U;
            dg = (dc >> 8) & 255U;
            db = dc & 255U;
            ia = 255U - sa;
            rr = (sr * sa + dr * ia + 127U) / 255U;
            rg = (sg * sa + dg * ia + 127U) / 255U;
            rb = (sb * sa + db * ia + 127U) / 255U;
            ra = sa + (da * ia + 127U) / 255U;
            w->fb[(int)dy * PRLP2D_W + (int)dx] = (ra << 24) | (rr << 16) | (rg << 8) | rb;
        }
    }
    return SA89_PROVIDER_HANDLED;
}

static unsigned int prlp2d_overlay_color_argb(TextOverlayColor color) {
    unsigned int a;
    unsigned int r;
    unsigned int g;
    unsigned int b;
    a = (unsigned int)color.a;
    r = (unsigned int)color.r;
    g = (unsigned int)color.g;
    b = (unsigned int)color.b;
    return (a << 24) | (r << 16) | (g << 8) | b;
}


static unsigned int prlp2d_ui_color(unsigned long c) {
    unsigned long r;
    unsigned long g;
    unsigned long b;
    unsigned long a;
    if (c <= 0xFFFFFFUL) return (unsigned int)(0xFF000000UL | c);
    r = (c >> 24) & 255UL;
    g = (c >> 16) & 255UL;
    b = (c >> 8) & 255UL;
    a = c & 255UL;
    if (a == 0UL) a = 255UL;
    return (unsigned int)((a << 24) | (r << 16) | (g << 8) | b);
}

static int prlp2d_text_fill_rect(void *user, int x, int y, int ww, int hh, unsigned long argb)
{
    PRLP2DWorld *w;
    w = (PRLP2DWorld *)user;
    if (!w) return PRLP2DT89_PROVIDER_ERROR;
    prlp2d_rect(w, x, y, ww, hh, (unsigned int)argb);
    return PRLP2DT89_PROVIDER_HANDLED;
}

static int prlp2d_text_blit_alpha(void *user, const unsigned char *mask, int mask_w, int mask_h, int mask_stride, int dst_x, int dst_y, unsigned long argb)
{
    PRLP2DWorld *w;
    int x;
    int y;
    int rw;
    int rh;
    unsigned int ca;
    unsigned int cr;
    unsigned int cg;
    unsigned int cb;
    w = (PRLP2DWorld *)user;
    if (!w || !mask || mask_w <= 0 || mask_h <= 0 || mask_stride < mask_w) return PRLP2DT89_PROVIDER_ERROR;
    rw = prlp2d_render_width(w);
    rh = prlp2d_render_height(w);
    ca = ((unsigned int)argb >> 24) & 255U;
    cr = ((unsigned int)argb >> 16) & 255U;
    cg = ((unsigned int)argb >> 8) & 255U;
    cb = (unsigned int)argb & 255U;
    for (y = 0; y < mask_h; ++y) {
        int dy;
        dy = dst_y + y;
        if (dy < 0 || dy >= rh) continue;
        for (x = 0; x < mask_w; ++x) {
            int dx;
            unsigned int ma;
            unsigned int sa;
            unsigned int dc;
            unsigned int da, dr, dg, db, ia;
            unsigned int rr, rg, rb, ra;
            dx = dst_x + x;
            if (dx < 0 || dx >= rw) continue;
            ma = (unsigned int)mask[y * mask_stride + x];
            if (ma == 0U) continue;
            sa = (ca * ma + 127U) / 255U;
            dc = w->fb[dy * PRLP2D_W + dx];
            da = (dc >> 24) & 255U; dr = (dc >> 16) & 255U; dg = (dc >> 8) & 255U; db = dc & 255U;
            ia = 255U - sa;
            rr = (cr * sa + dr * ia + 127U) / 255U;
            rg = (cg * sa + dg * ia + 127U) / 255U;
            rb = (cb * sa + db * ia + 127U) / 255U;
            ra = sa + (da * ia + 127U) / 255U;
            w->fb[dy * PRLP2D_W + dx] = (ra << 24) | (rr << 16) | (rg << 8) | rb;
        }
    }
    return PRLP2DT89_PROVIDER_HANDLED;
}

static void prlp2d_ui_draw_rect(void *user, int x, int y, int ww, int hh, unsigned long rgb) {
    PRLP2DWorld *gw;
    gw = (PRLP2DWorld *)user;
    if (gw == NULL) return;
    prlp2d_rect(gw, x, y, ww, hh, prlp2d_ui_color(rgb));
}

static void prlp2d_ui_draw_frame(void *user, int x, int y, int ww, int hh, unsigned long rgb) {
    PRLP2DWorld *gw;
    unsigned int c;
    gw = (PRLP2DWorld *)user;
    if (gw == NULL || ww <= 0 || hh <= 0) return;
    c = prlp2d_ui_color(rgb);
    prlp2d_rect(gw, x, y, ww, 1, c);
    prlp2d_rect(gw, x, y + hh - 1, ww, 1, c);
    prlp2d_rect(gw, x, y, 1, hh, c);
    prlp2d_rect(gw, x + ww - 1, y, 1, hh, c);
}

static void prlp2d_ui_draw_line(void *user, int x1, int y1, int x2, int y2, unsigned long rgb) {
    PRLP2DWorld *gw;
    int dx;
    int dy;
    int sx;
    int sy;
    int err;
    int e2;
    int i;
    unsigned int c;
    gw = (PRLP2DWorld *)user;
    if (gw == NULL) return;
    c = prlp2d_ui_color(rgb);
    dx = x2 > x1 ? x2 - x1 : x1 - x2;
    dy = y2 > y1 ? y2 - y1 : y1 - y2;
    sx = x1 < x2 ? 1 : -1;
    sy = y1 < y2 ? 1 : -1;
    err = dx - dy;
    for (i = 0; i < 1024; ++i) {
        prlp2d_rect(gw, x1, y1, 1, 1, c);
        if (x1 == x2 && y1 == y2) break;
        e2 = err * 2;
        if (e2 > -dy) { err -= dy; x1 += sx; }
        if (e2 < dx) { err += dx; y1 += sy; }
    }
}

static void prlp2d_ui_draw_text(void *user, int x, int y, const char *text, unsigned long rgb) {
    PRLP2DWorld *gw;
    gw = (PRLP2DWorld *)user;
    if (gw == NULL || text == NULL) return;
    (void)prlp2d_text89_draw(text, x, y, 8, (unsigned long)prlp2d_ui_color(rgb));
}

static void prlp2d_host_log(void *user, const char *text) { (void)user; (void)text; }
static void prlp2d_host_set_int(void *user, const char *key, long value) { (void)user; (void)key; (void)value; }
static void prlp2d_host_set_str(void *user, const char *key, const char *value) { (void)user; (void)key; (void)value; }

static void prlp2d_overlay_backend_rect(void *user_data, int x, int y, int ww, int hh, TextOverlayColor color) {
    PRLP2DWorld *w;
    w = (PRLP2DWorld *)user_data;
    if (w == NULL) return;
    prlp2d_rect(w, x, y, ww, hh, prlp2d_overlay_color_argb(color));
}

static void prlp2d_overlay_backend_text(void *user_data, const char *text, int len, int x, int y, int size, TextOverlayColor color) {
    char temp[512];
    int n;
    int pixel_size;
    (void)user_data;
    if (text == NULL || len <= 0) return;
    n = len;
    if (n >= (int)sizeof(temp)) n = (int)sizeof(temp) - 1;
    memcpy(temp, text, (size_t)n);
    temp[n] = '\0';
    pixel_size = size * 8;
    if (pixel_size < 8) pixel_size = 8;
    (void)prlp2d_text89_draw(temp, x, y, pixel_size, (unsigned long)prlp2d_overlay_color_argb(color));
}

static void prlp2d_overlay_prepare(PRLP2DWorld *w) {
    PRLP2DEntity *e;
    unsigned long now_ms;
    int hp;
    int max_hp;
    if (w == NULL) return;
    w->overlay_backend.user_data = w;
    w->overlay_backend.draw_filled_rect = prlp2d_overlay_backend_rect;
    w->overlay_backend.draw_text = prlp2d_overlay_backend_text;
    w->overlay_backend.measure_text = NULL;
    hp = 0;
    max_hp = 0;
    if (w->active_actor >= 0 && w->active_actor < PRLP2D_MAX_ENT && w->ent[w->active_actor].active) {
        e = &w->ent[w->active_actor];
        hp = e->hp;
        max_hp = e->max_hp;
    }
    PRLP2D_SNPRINTF(w->overlay_text, (int)sizeof(w->overlay_text),
        "PinkRoseLittlePixel2DEngine V6.44 UI\nHP:%d/%d SHOT:%d PICK:%d\nDDSL:%d FPI:%d",
        hp, max_hp, w->projectiles_spawned, w->pickups_taken, w->ddsl_count, w->fpi_count);
#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
    textoverlay_runtime_invalidate_cache(&w->overlay_rt);
#endif
    now_ms = (unsigned long)(w->frames * 16);
    textoverlay_show(&w->overlay_rt, w->overlay_text, now_ms, 0UL);
    w->overlay_ready = 1;
}


static PRLP2DEntity *prlp2d_find_entity_id(PRLP2DWorld *w, int id)
{
    int i;
    if (!w || id < 0) return NULL;
    for (i = 0; i < PRLP2D_MAX_ENT; ++i) {
        if (w->ent[i].active && w->ent[i].id == id) return &w->ent[i];
    }
    return NULL;
}

static int prlp2d_sprite_frame_metrics(PRLP2DEntity *e,
                                   int *out_w, int *out_h,
                                   int *out_visible_bottom,
                                   int *out_origin_x, int *out_origin_y,
                                   int *out_offset_x, int *out_offset_y)
{
    SpriteAsset89 *assets;
    SA89_Player *sp;
    const SA89_Frame *frame;
    SA89_Source *source;
    SA89_ImageView view;
    int fw;
    int fh;
    int visible_bottom;
    int origin_x;
    int origin_y;
    int offset_x;
    int offset_y;
    int r;
    int xx;
    int yy;
    int found;
    if (!e || e->sprite_player == SA89_INVALID_ID) return 0;
    assets = prlp2d_sprite_assets();
    if (!assets || e->sprite_player >= assets->player_count) return 0;
    sp = &assets->players[e->sprite_player];
    frame = sa89_player_current_frame(assets, e->sprite_player);
    if (!frame || frame->source_id >= assets->source_count) return 0;
    source = &assets->sources[frame->source_id];
    if (!source->acquired) {
        if (!assets->image_provider.acquire) return 0;
        r = assets->image_provider.acquire(assets->image_provider.user, source->path,
                                           &source->image_handle,
                                           &source->width, &source->height,
                                           &source->embedded_frames);
        if (r != SA89_PROVIDER_HANDLED) return 0;
        source->acquired = 1U;
    }
    fw = frame->w > 0 ? (int)frame->w : (int)source->width;
    fh = frame->h > 0 ? (int)frame->h : (int)source->height;
    if (fw < 1 || fh < 1) return 0;
    origin_x = 0;
    origin_y = 0;
    if (sp->asset_id < assets->asset_count) {
        origin_x = (int)assets->assets[sp->asset_id].origin_x;
        origin_y = (int)assets->assets[sp->asset_id].origin_y;
    }
    offset_x = (int)frame->offset_x;
    offset_y = (int)frame->offset_y;
    visible_bottom = fh;
    if (assets->image_provider.get_frame) {
        memset(&view, 0, sizeof(view));
        r = assets->image_provider.get_frame(assets->image_provider.user,
                                             source->image_handle,
                                             frame->source_frame, &view);
        if (r == SA89_PROVIDER_HANDLED && view.pixels != NULL && view.stride >= view.width * 4U) {
            int sx;
            int sy;
            int max_x;
            int max_y;
            sx = frame->x > 0 ? (int)frame->x : 0;
            sy = frame->y > 0 ? (int)frame->y : 0;
            max_x = sx + fw;
            max_y = sy + fh;
            if (max_x > (int)view.width) max_x = (int)view.width;
            if (max_y > (int)view.height) max_y = (int)view.height;
            found = 0;
            visible_bottom = 0;
            for (yy = sy; yy < max_y; ++yy) {
                const sa89_u8 *row;
                row = view.pixels + (sa89_u32)yy * view.stride;
                for (xx = sx; xx < max_x; ++xx) {
                    if (row[(sa89_u32)xx * 4U + 3U] != 0U) {
                        visible_bottom = (yy - sy) + 1;
                        found = 1;
                    }
                }
            }
            if (!found) visible_bottom = fh;
        }
    }
    if (out_w) *out_w = fw;
    if (out_h) *out_h = fh;
    if (out_visible_bottom) *out_visible_bottom = visible_bottom;
    if (out_origin_x) *out_origin_x = origin_x;
    if (out_origin_y) *out_origin_y = origin_y;
    if (out_offset_x) *out_offset_x = offset_x;
    if (out_offset_y) *out_offset_y = offset_y;
    return 1;
}

static int prlp2d_sprite_scaled_screen_metrics(PRLP2DWorld *w, PRLP2DEntity *e,
                                           int *out_w, int *out_h, int *out_visible_bottom,
                                           int *out_origin_x, int *out_origin_y,
                                           int *out_offset_x, int *out_offset_y)
{
    int fw;
    int fh;
    int vb;
    int ox;
    int oy;
    int fx;
    int fy;
    gs89_s32 sw;
    gs89_s32 sh;
    gs89_s32 svb;
    int rw;
    int rh;
    int cw;
    int ch;
    if (!w || !e) return 0;
    if (!prlp2d_sprite_frame_metrics(e, &fw, &fh, &vb, &ox, &oy, &fx, &fy)) return 0;
    sw = (gs89_s32)fw;
    sh = (gs89_s32)fh;
    if (!gs89_resolve_size(&e->graphic_scale, (gs89_s32)fw, (gs89_s32)fh, &sw, &sh)) return 0;
    svb = gs89_scale_y(&e->graphic_scale, (gs89_s32)fw, (gs89_s32)fh, (gs89_s32)vb);
    rw = prlp2d_render_width(w);
    rh = prlp2d_render_height(w);
    cw = prlp2d_camera_width(w);
    ch = prlp2d_camera_height(w);
    if (out_w) {
        *out_w = ((int)sw * rw + cw / 2) / cw;
        if (*out_w < 1) *out_w = 1;
    }
    if (out_h) {
        *out_h = ((int)sh * rh + ch / 2) / ch;
        if (*out_h < 1) *out_h = 1;
    }
    if (out_visible_bottom) {
        *out_visible_bottom = ((int)svb * rh + ch / 2) / ch;
        if (*out_visible_bottom < 1) *out_visible_bottom = 1;
    }
    if (out_origin_x) *out_origin_x = ox;
    if (out_origin_y) *out_origin_y = oy;
    if (out_offset_x) *out_offset_x = fx;
    if (out_offset_y) *out_offset_y = fy;
    return 1;
}

static int prlp2d_attached_visual_screen_position(PRLP2DWorld *w, PRLP2DEntity *e, int *out_x, int *out_y)
{
    PRLP2DEntity *parent;
    int px;
    int py;
    int pw;
    int ph;
    int fw;
    int fh;
    int visible_bottom;
    int origin_x;
    int origin_y;
    int offset_x;
    int offset_y;
    int x;
    int y;
    int used_bottom;
    if (!w || !e || !out_x || !out_y || e->parent_id < 0) return 0;
    parent = prlp2d_find_entity_id(w, e->parent_id);
    if (!parent) return 0;
    if (e->inherit_facing) e->facing = parent->facing;
    px = prlp2d_world_screen_x(w, parent->x);
    py = prlp2d_world_screen_y(w, parent->y);
    pw = prlp2d_world_screen_w(w, parent->w);
    ph = prlp2d_world_screen_h(w, parent->h);
    if (!prlp2d_sprite_scaled_screen_metrics(w, e, &fw, &fh, &visible_bottom,
                                         &origin_x, &origin_y, &offset_x, &offset_y)) {
        *out_x = px;
        *out_y = py;
        return 1;
    }
    if (e->attach_anchor == PRLP2D_ATTACH_FEET || e->attach_anchor == PRLP2D_ATTACH_BOTTOM_CENTER) {
        used_bottom = e->attach_anchor == PRLP2D_ATTACH_FEET ? visible_bottom : fh;
        x = px + pw / 2 - fw / 2 + origin_x - offset_x;
        y = py + ph - used_bottom + origin_y - offset_y;
        *out_x = x;
        *out_y = y;
        w->visual_anchor_draws++;
        w->visual_anchor_error_last = (y - origin_y + offset_y + used_bottom) - (py + ph);
        return 1;
    }
    *out_x = px;
    *out_y = py;
    return 1;
}

static int prlp2d_render_entity_sprite(PRLP2DWorld *w, PRLP2DEntity *e, int x, int y)
{
    SpriteAsset89 *assets;
    SA89_Player *sp;
    const SA89_Frame *frame;
    SA89_Source *source;
    int drew;
    int tile_w;
    int tile_h;
    gs89_s32 scaled_tile_w;
    gs89_s32 scaled_tile_h;
    int tx;
    int ty;
    if (!w || !e || e->sprite_player == SA89_INVALID_ID) return 0;
    assets = prlp2d_sprite_assets();
    if (!assets || e->sprite_player >= assets->player_count) return 0;
    sp = &assets->players[e->sprite_player];
    w->sprite_draw_scale = e->graphic_scale;
    if ((e->kind == PRLP2D_KIND_ACTOR || e->kind == PRLP2D_KIND_ENEMY || e->kind == PRLP2D_KIND_VISUAL) && e->facing < 0) sp->draw_flags |= SA89_DRAW_FLIP_X;
    else sp->draw_flags &= ~SA89_DRAW_FLIP_X;
    if (!e->sprite_tile) {
        sa89_player_set_position(assets, e->sprite_player, (sa89_s32)x, (sa89_s32)y);
        return sa89_player_render(assets, e->sprite_player);
    }

    w->sprite_clip_active = 1;
    w->sprite_clip_x = x;
    w->sprite_clip_y = y;
    w->sprite_clip_w = prlp2d_world_screen_w(w, e->w);
    w->sprite_clip_h = prlp2d_world_screen_h(w, e->h);
    if (w->sprite_clip_w < 1) w->sprite_clip_w = 1;
    if (w->sprite_clip_h < 1) w->sprite_clip_h = 1;

    sa89_player_set_position(assets, e->sprite_player, (sa89_s32)x, (sa89_s32)y);
    drew = sa89_player_render(assets, e->sprite_player);
    if (drew) w->sprite_tile_draws++;
    frame = sa89_player_current_frame(assets, e->sprite_player);
    if (!drew || !frame || frame->source_id >= assets->source_count) {
        w->sprite_clip_active = 0;
        return drew;
    }
    source = &assets->sources[frame->source_id];
    tile_w = frame->w > 0 ? (int)frame->w : (int)source->width;
    tile_h = frame->h > 0 ? (int)frame->h : (int)source->height;
    scaled_tile_w = (gs89_s32)tile_w;
    scaled_tile_h = (gs89_s32)tile_h;
    (void)gs89_resolve_size(&e->graphic_scale, (gs89_s32)tile_w, (gs89_s32)tile_h, &scaled_tile_w, &scaled_tile_h);
    tile_w = (int)scaled_tile_w;
    tile_h = (int)scaled_tile_h;
    if (tile_w < 1 || tile_h < 1) {
        w->sprite_clip_active = 0;
        return drew;
    }
    for (ty = 0; (float)ty < e->h; ty += tile_h) {
        for (tx = 0; (float)tx < e->w; tx += tile_w) {
            int sx;
            int sy;
            if (tx == 0 && ty == 0) continue;
            sx = prlp2d_world_screen_x(w, e->x + (float)tx);
            sy = prlp2d_world_screen_y(w, e->y + (float)ty);
            sa89_player_set_position(assets, e->sprite_player, (sa89_s32)sx, (sa89_s32)sy);
            if (sa89_player_render(assets, e->sprite_player)) { drew = 1; w->sprite_tile_draws++; }
        }
    }
    sa89_player_set_position(assets, e->sprite_player, (sa89_s32)x, (sa89_s32)y);
    w->sprite_clip_active = 0;
    return drew;
}

static void prlp2d_outline(PRLP2DWorld *w, int x, int y, int ww, int hh, unsigned int c)
{
    if (!w || ww < 1 || hh < 1) return;
    prlp2d_rect(w, x, y, ww, 1, c);
    prlp2d_rect(w, x, y + hh - 1, ww, 1, c);
    prlp2d_rect(w, x, y, 1, hh, c);
    prlp2d_rect(w, x + ww - 1, y, 1, hh, c);
}

static int prlp2d_visual_debug_bbox(PRLP2DWorld *w, PRLP2DEntity *e,
                                int *out_x, int *out_y, int *out_w, int *out_h,
                                int *out_anchor_x, int *out_anchor_y)
{
    PRLP2DEntity *parent;
    int px;
    int py;
    int pw;
    int ph;
    int sw;
    int sh;
    int vb;
    int ox;
    int oy;
    int fx;
    int fy;
    int used_bottom;
    (void)ox; (void)oy; (void)fx; (void)fy;
    if (!w || !e || e->kind != PRLP2D_KIND_VISUAL || e->parent_id < 0) return 0;
    parent = prlp2d_find_entity_id(w, e->parent_id);
    if (!parent) return 0;
    if (!prlp2d_sprite_scaled_screen_metrics(w, e, &sw, &sh, &vb, &ox, &oy, &fx, &fy)) return 0;
    px = prlp2d_world_screen_x(w, parent->x);
    py = prlp2d_world_screen_y(w, parent->y);
    pw = prlp2d_world_screen_w(w, parent->w);
    ph = prlp2d_world_screen_h(w, parent->h);
    used_bottom = e->attach_anchor == PRLP2D_ATTACH_FEET ? vb : sh;
    if (out_x) *out_x = px + pw / 2 - sw / 2;
    if (out_y) *out_y = py + ph - used_bottom;
    if (out_w) *out_w = sw;
    if (out_h) *out_h = sh;
    if (out_anchor_x) *out_anchor_x = px + pw / 2;
    if (out_anchor_y) *out_anchor_y = py + ph;
    return 1;
}

static void prlp2d_render_visual_debug_overlay(PRLP2DWorld *w)
{
    int i;
    if (!w || !w->visual_overlay) return;
    for (i = 0; i < PRLP2D_MAX_ENT; ++i) {
        PRLP2DEntity *e;
        int x;
        int y;
        int ww;
        int hh;
        e = &w->ent[i];
        if (!e->active) continue;
        if (e->kind != PRLP2D_KIND_VISUAL) {
            x = prlp2d_world_screen_x(w, e->x);
            y = prlp2d_world_screen_y(w, e->y);
            ww = prlp2d_world_screen_w(w, e->w);
            hh = prlp2d_world_screen_h(w, e->h);
            prlp2d_outline(w, x, y, ww, hh, e->control ? 0xFF33AAFFu : 0xFFFFFFFFu);
        } else if (e->parent_id >= 0) {
            int ax;
            int ay;
            if (prlp2d_visual_debug_bbox(w, e, &x, &y, &ww, &hh, &ax, &ay)) {
                prlp2d_outline(w, x, y, ww, hh, 0xFFFF33FFu);
                prlp2d_rect(w, ax - 2, ay, 5, 1, 0xFFFFFF33u);
                prlp2d_rect(w, ax, ay - 2, 1, 5, 0xFFFFFF33u);
            }
        }
    }
}

static void prlp2d_render(PRLP2DWorld *w) {
    int i;
    int x;
    int y;
    unsigned int c;
    int drew_sprite;
    double t0;
    double t1;
    t0 = prlp2d_now();
    prlp2d_clear(w, 0xFF101018u);
    w->sprite_tile_draws = 0U;
    w->visual_anchor_draws = 0U;
    w->visual_anchor_error_last = 0;
    prlp2d_sprite_stack_tick(16U);
    for (i = 0; i < PRLP2D_MAX_ENT; i++) {
        if (!w->ent[i].active) continue;
        if (w->ent[i].kind == PRLP2D_KIND_VISUAL && w->ent[i].parent_id >= 0) {
            if (!prlp2d_attached_visual_screen_position(w, &w->ent[i], &x, &y)) continue;
        } else {
            x = prlp2d_world_screen_x(w, w->ent[i].x);
            y = prlp2d_world_screen_y(w, w->ent[i].y);
        }
        c = 0xFF808080u;
        if (w->ent[i].kind == PRLP2D_KIND_ACTOR) c = (i == w->active_actor) ? 0xFF33AAFFu : 0xFFCC3333u;
        if (w->ent[i].kind == PRLP2D_KIND_SOLID) c = 0xFF606070u;
        if (w->ent[i].kind == PRLP2D_KIND_PROJECTILE) {
            c = 0xFFFFFF33u;
            if (w->ent[i].projectile_type == 2) c = 0xFF33FF66u;
            if (w->ent[i].projectile_type == 3) c = 0xFF66DDFFu;
        }
        if (w->ent[i].kind == PRLP2D_KIND_PICKUP) c = 0xFF33FF66u;
        if (w->ent[i].kind == PRLP2D_KIND_ENEMY) c = 0xFFFF6644u;
        drew_sprite = 0;
        if (w->visual_mode == PRLP2D_VISUAL_WITHSPRITE) drew_sprite = prlp2d_render_entity_sprite(w, &w->ent[i], x, y);
        if (w->visual_mode == PRLP2D_VISUAL_WITHOUTSPRITE && w->ent[i].kind != PRLP2D_KIND_VISUAL) {
            prlp2d_rect(w, x, y, prlp2d_world_screen_w(w, w->ent[i].w), prlp2d_world_screen_h(w, w->ent[i].h), c);
        } else if (!drew_sprite && w->ent[i].draw_body) {
            prlp2d_rect(w, x, y, prlp2d_world_screen_w(w, w->ent[i].w), prlp2d_world_screen_h(w, w->ent[i].h), c);
        }
        if (w->debug_hitboxes && !w->visual_overlay && w->ent[i].kind != PRLP2D_KIND_VISUAL) {
            int hw;
            int hh;
            hw = prlp2d_world_screen_w(w, w->ent[i].w);
            hh = prlp2d_world_screen_h(w, w->ent[i].h);
            prlp2d_rect(w, x, y, hw, 1, 0xFFFFFFFFu);
            prlp2d_rect(w, x, y + hh - 1, hw, 1, 0xFFFFFFFFu);
            prlp2d_rect(w, x, y, 1, hh, 0xFFFFFFFFu);
            prlp2d_rect(w, x + hw - 1, y, 1, hh, 0xFFFFFFFFu);
        }
    }
    gs89_identity(&w->sprite_draw_scale);
    if (w->visual_mode == PRLP2D_VISUAL_WITHSPRITE) prlp2d_sprite_stack_render_free();
    prlp2d_primitive_stack_flush();
    prlp2d_text89_render_displayables();
    prlp2d_render_visual_debug_overlay(w);
    if (w->ui_ready) {
        PRLP2DEntity *a;
        double u0;
        double u1;
        int hp;
        int max_hp;
        int menu_open;
        hp = 0;
        max_hp = 1;
        if (w->active_actor >= 0 && w->active_actor < PRLP2D_MAX_ENT && w->ent[w->active_actor].active) {
            a = &w->ent[w->active_actor];
            hp = a->hp;
            max_hp = a->max_hp;
            prlp2d_upgrade_pack_set_player_pose((int)a->x, (int)a->y, (int)a->w, (int)a->h, a->facing >= 0 ? 0 : 180);
        }
        menu_open = w->ui_menu_open;
        prlp2d_upgrade_pack_input(menu_open, 0, 0, 0, 0, 0, 0);
        prlp2d_upgrade_pack_tick((unsigned long)w->frames);
        u0 = prlp2d_now();
        prlp2d_upgrade_pack_render_hud_bars(&w->ui_draw_api, hp, max_hp, w->projectiles_spawned, w->pickups_taken);
        u1 = prlp2d_now();
        w->prof[PRLP2D_PROF_BVH_GBAR] += u1 - u0;
        u0 = prlp2d_now();
        if (menu_open) prlp2d_upgrade_pack_render_menu_overlay(&w->ui_draw_api);
        u1 = prlp2d_now();
        w->prof[PRLP2D_PROF_LUMI_GMENU] += u1 - u0;
    }
    prlp2d_overlay_prepare(w);
    if (w->overlay_ready) {
        textoverlay_draw(&w->overlay_backend, &w->overlay_rt, prlp2d_render_width(w), prlp2d_render_height(w), &w->overlay_cfg, (unsigned long)(w->frames * 16));
    }
    t1 = prlp2d_now();
    w->prof[PRLP2D_PROF_RENDER] += t1 - t0;
}

static int prlp2d_write_ppm(PRLP2DWorld *w, const char *path) {
    FILE *f;
    int x;
    int y;
    int rw;
    int rh;
    unsigned int c;
    unsigned char rgb[3];
    f = fopen(path, "wb");
    if (f == NULL) return 0;
    rw = prlp2d_render_width(w);
    rh = prlp2d_render_height(w);
    fprintf(f, "P6\n%d %d\n255\n", rw, rh);
    for (y = 0; y < rh; ++y) {
        for (x = 0; x < rw; ++x) {
            c = w->fb[y * PRLP2D_W + x];
            rgb[0] = (unsigned char)((c >> 16) & 255u);
            rgb[1] = (unsigned char)((c >> 8) & 255u);
            rgb[2] = (unsigned char)(c & 255u);
            fwrite(rgb, 1, 3, f);
        }
    }
    fclose(f);
    return 1;
}

static void prlp2d_write_perf(PRLP2DWorld *w, const char *path, double total_sec) {
    FILE *f;
    const char *names[PRLP2D_PROF_COUNT];
    int i;
    double fps;
    double msf;
    names[0] = "input_scan";
    names[1] = "script_dispatch";
    names[2] = "fpi_ai";
    names[3] = "scripted_physics";
    names[4] = "collision_slot";
    names[5] = "projectiles";
    names[6] = "pickups_luv";
    names[7] = "camera_nakama";
    names[8] = "render_rect";
    names[9] = "ui_bvh_gbar";
    names[10] = "ui_lumi_gmenu";
    fps = total_sec > 0.0 ? ((double)w->frames / total_sec) : 0.0;
    msf = w->frames > 0 ? (total_sec * 1000.0 / (double)w->frames) : 0.0;
    f = fopen(path, "w");
    if (f == NULL) return;
    fprintf(f, "metric,value\n");
    fprintf(f, "frames,%d\n", w->frames);
    fprintf(f, "seconds,%.6f\n", total_sec);
    fprintf(f, "fps,%.2f\n", fps);
    fprintf(f, "ms_per_frame,%.4f\n", msf);
    fprintf(f, "rss_kb,%ld\n", prlp2d_rss_kb());
    fprintf(f, "projectiles_spawned,%d\n", w->projectiles_spawned);
    fprintf(f, "projectile_hits,%d\n", w->projectile_hits);
    fprintf(f, "pickups_taken,%d\n", w->pickups_taken);
    fprintf(f, "\nsection,total_ms,ms_per_frame,percent\n");
    for (i = 0; i < PRLP2D_PROF_COUNT; i++) {
        fprintf(f, "%s,%.6f,%.6f,%.2f\n", names[i], w->prof[i] * 1000.0, w->frames > 0 ? w->prof[i] * 1000.0 / (double)w->frames : 0.0, total_sec > 0.0 ? (w->prof[i] * 100.0 / total_sec) : 0.0);
    }
    fclose(f);
}

static void prlp2d_write_lib_manifest(const char *path) {
    FILE *f;
    static const char *libs[PRLP2D_LIBS] = {
        "01 gxlib2d transform math", "02 giffykin89 fixed/query/tilemap", "03 numsys fixed numeric packs",
        "04 ecs89 entity storage", "05 world2d solids/collision", "06 hadron_falcon AABB diagnostics",
        "07 rt_time/timeclocker", "08 input_scanner", "09 input_hook", "10 polls key backend",
        "11 scanemu rebind storage", "12 condor_evact events", "13 flags/flagstore", "14 api_telecom dispatch",
        "15 GFO object DSL", "16 RPYL boot DSL", "17 DDSL2 mechanics DSL", "18 FPI classic AI DSL",
        "19 GravScript physics constants", "20 Nakama camera DSL", "21 BVH HUD DSL", "22 HBX combat/hitboxes",
        "23 LuvScript pickups/inventory", "24 LUMI menu DSL", "25 ScreenLang screens", "26 TLPTL doors DSL",
        "27 GateCore door actuator", "28 ATL-N cutscene DSL", "29 Skyhigh control DSL", "30 GM room YY layout",
        "31 imgcc0 PNG/BMP/TGA/GIF/etc codecs", "32 visual_stack2d framebuffer", "33 anim2d_fixed",
        "34 gbar89 bars", "35 gmenu89 menu widgets", "36 gscreen89 screen widgets", "37 gv2d vision sensors",
        "38 giffy_phys2d opt-in physics", "39 pbb2d projectile core", "40 pbb_item_system items",
        "41 gkinv inventory", "42 VNglutoNeu narrative VM", "43 vnrb bridge", "44 BigVaderHudder full package",
        "45 rpyl source package", "46 Howlund Window Maker 89 facade", "47 hostaile backend", "48 presentators backend",
        "49 nem_c89 placeholder", "50 gth threading package",
        "51 actor_system89 agnostic actors", "52 equipment_system89 provider equipment",
        "53 var_manager89 dynamic storage", "54 var_dsl89 variable authoring",
        "55 var_runtime89 provider routing", "56 invariantSpecialoperations_89 relations",
        "57 gfaction89 separate factions", "58 class_manager89 external-instance classes",
        "59 thing_system89 isolated identity", "60 GEDER truth gate pipeline",
        "61 cycler89 generic cycling", "62 conf_total config parser",
        "63 scanemu89 fixed rebind storage", "64 condor_evact89 context events",
        "65 gbar89 visual v0.4 namespaced fusion",
        "66 SpriteAsset89 provider sprite runtime", "67 SpriteVerbs89 DSL sprite semantics",
        "68 AssetRoute89 RenPy-like asset routing",
        "69 StaticSprite89 static sprite descriptor", "70 ImageSequencer89 timed image sequences",
        "71 RenList89 RenPy-like authoring IR", "72 TileCell89 atlas/grid cells",
        "73 GMSpritestrip89 GameMaker strip/subimages", "74 SpriteVerbsMicroBridge89 lazy bridge",
        "75 GenWinConfigC89 native window state", "76 GWinVrbs89 window verbs",
        "77 GeneralVideoConfigC89 presentation state", "78 GenVidVerbs89 video verbs",
        "79 GameplayScreenSizeC89 logical camera/scene", "80 GmplySS89 gameplay screen verbs",
        "81 primitive2d_database89 encyclopedic geometry", "82 Primitive2DBridge89 provider geometry bridge",
        "83 PrimitiveVerbs89 figure nouns", "84 DroVerb89 show/draw macro router",
        "85 PRLP2DPresentSwitch89 hot-reload presentation providers", "86 PRLP2DCameraFollow89 script-driven follow camera",
        "87 GraphicsScale89 visual image/animation scaling",
        "88 GoldieAudio89 recursive matryoshka audio runtime",
        "89 PRLP2DAudioStack89 asset-route audio service",
        "90 MonikaFontCore89 multi-format text/font core",
        "91 PRLP2DTextStack89 provider text/displayable service",
        "92 PRLP2DOTFRaster89 fixed CFF/CFF2 outline raster"
    };
    int i;
    f = fopen(path, "w");
    if (f == NULL) return;
    fprintf(f, "# PinkRoseLittlePixel2DEngine v6.45 library order\n\n");
    fprintf(f, "This build links the vendor source list and exercises a clean generic runner. Runtime gameplay is no longer hardcoded by genre.\n\n");
    fprintf(f, "| Step | Library/system | Status | Runtime role |\n|---:|---|---|---|\n");
    for (i = 0; i < PRLP2D_LIBS; i++) {
        fprintf(f, "| %02d | %s | compiled/linked | staged for generic runner slots |\n", i + 1, libs[i]);
    }
    fclose(f);
}

static void prlp2d_run_headless(PRLP2DWorld *w, int frames, const char *preview) {
    int i;
    double start;
    double end;
    start = prlp2d_now();
    for (i = 0; i < frames; i++) {
        prlp2d_step_world(w, 1, i);
        (void)prlp2dp89_poll_hot_reload(&w->presentation, (unsigned int)w->frames);
        prlp2d_visual_debug_poll(w);
        w->fb = prlp2dp89_buffer(&w->presentation);
        prlp2d_render(w);
    }
    end = prlp2d_now();
    prlp2d_write_ppm(w, preview);
    prlp2d_write_perf(w, "build/perf_report.csv", end - start);
    prlp2d_write_lib_manifest("build/library_integration_order.md");
    printf("PinkRoseLittlePixel2DEngine v6.45 FONT RUNTIME headless/profiler OK\n");
    printf("frames=%d seconds=%.6f fps=%.2f ms_frame=%.4f rss_kb=%ld\n", w->frames, end - start, (end - start) > 0.0 ? (double)w->frames / (end - start) : 0.0, w->frames > 0 ? (end - start) * 1000.0 / (double)w->frames : 0.0, prlp2d_rss_kb());
    printf("projectiles=%d hits=%d pickups=%d preview=%s\n", w->projectiles_spawned, w->projectile_hits, w->pickups_taken, preview);
    printf("official: rpyl=%d ddsl2=%d fpi=%d fpi_ticks=%d gkin_queries=%d gkin_fallback=%d gx2d_writes=%d ddsl_emits=%d ddsl_rules=%d ddsl_src=%d keyoralias_generic=1\n", w->rpyl_official_ready, w->ddsl_official_ready, w->fpi_official_ready, w->fpi_official_ticks, w->gkin_official_queries, w->gkin_fallback_queries, w->gx2d_action_writes, w->ddsl_emit_count, w->ddsl_count, w->ddsl_official_len);
    printf("fluidum: ready=%d services=%d/%d status=%s thing_identity=%s\n", prlp2d_fluidum_services_ready(), prlp2d_fluidum_services_ready_count(), PRLP2DFS_SERVICE_COUNT, prlp2d_fluidum_services_status(), prlp2d_fluidum_thing_identity_mode() == PRLP2DFS_THING_IDENTITY_ISOLATED ? "isolated" : "unknown");
    printf("sprite_stack: ready=%d routes=%u assets=%u players=%u\n", prlp2d_sprite_stack_ready(), (unsigned)prlp2d_asset_routes()->entry_count, (unsigned)prlp2d_sprite_assets()->asset_count, (unsigned)prlp2d_sprite_assets()->player_count);
    printf("sprite_microbridge: installed=%d entries=%u\n",
           prlp2d_sprite_microbridge()->installed,
           (unsigned)prlp2d_sprite_microbridge()->entry_count);
    printf("primitive_stack: ready=%d shapes=%u droverb_providers=%u draws=%u\n",
           prlp2d_primitive_stack_ready(), p2d89_shape_count(),
           (unsigned)prlp2d_droverbs()->provider_count,
           prlp2d_primitive_stack_draw_count());
    printf("display_sextet: ready=%d window=%dx%d video=%dx%d output=%dx%d present=%d,%d,%dx%d camera=%dx%d scene=%dx%d cam=%d,%d scale=%s\n",
           w->display.ready,
           w->display.window.config.client_width, w->display.window.config.client_height,
           w->display.video.config.resolution_width, w->display.video.config.resolution_height,
           w->display.video.output_width, w->display.video.output_height,
           w->display.video.presentation.x, w->display.video.presentation.y,
           w->display.video.presentation.width, w->display.video.presentation.height,
           w->display.gameplay.config.camera_draw_width, w->display.gameplay.config.camera_draw_height,
           w->display.gameplay.config.scene_screen_width, w->display.gameplay.config.scene_screen_height,
           w->display.gameplay.config.camera_x, w->display.gameplay.config.camera_y,
           gvc89_scale_name(w->display.video.config.scale_mode));
    printf("sprite_tiling: draws_last_frame=%u\n", w->sprite_tile_draws);
    printf("visual_attach: draws=%u foot_error_px=%d\n", w->visual_anchor_draws, w->visual_anchor_error_last);
    printf("visual_mode: mode=%s overlay=%d hotreload=%d reload_checks=%u\n",
           prlp2d_visual_mode_name(w->visual_mode), w->visual_overlay, w->visual_hot_reload, w->visual_reload_checks);
    {
        PRLP2DAudioStats89 ast;
        PRLP2DTextStats89 tst;
        PRLP2DAudioStack89 *as;
        PRLP2DTextStack89 *ts;
        prlp2d_audio89_get_stats(&ast);
        prlp2d_text89_get_stats(&tst);
        as = prlp2d_audio89_state();
        ts = prlp2d_text89_state();
        printf("audio_stack: ready=%d backend=%d consoles=%u assets=%u plays=%lu/%lu services=%lu\n",
               prlp2d_audio89_ready(), goldie_audio89_backend(&as->audio), (unsigned)as->audio.console_count,
               as->asset_count, ast.play_success, ast.play_requests, ast.services);
        printf("text_stack: ready=%d font_loaded=%d raster=%d kind=%d fonts=%u styles=%u active=%s format=%s draws=%lu font=%lu fallback=%lu glyphs=%lu otf=%lu shows=%lu loads=%lu switches=%lu\n",
               prlp2d_text89_ready(), ts->font_loaded, ts->raster_ready, ts->raster_kind,
               (unsigned)ts->font_count, (unsigned)ts->style_count,
               prlp2d_text89_active_font_name(), prlp2d_text89_active_format_name(),
               tst.draw_calls, tst.font_draw_calls, tst.fallback_draw_calls, tst.glyph_blits,
               tst.otf_glyph_rasters, tst.show_calls, tst.font_loads, tst.font_switches);
    }
    printf("buster_spawned: small=%u medium=%u big=%u\n",
           w->buster_spawned[1], w->buster_spawned[2], w->buster_spawned[3]);
    printf("presentation: active=%s desired=%s hotreload=%d switches=%u reload_checks=%u\n",
           w->presentation.active_name, w->presentation.desired_name, w->presentation.hot_reload,
           w->presentation.switches, w->presentation.reload_checks);
    printf("camera_script: enabled=%d target_active_player=%d deadzone=%d,%d lookahead=%d,%d snap=%d viewport=%dx%d\n",
           w->camera_follow.enabled, w->camera_follow.target_active_player,
           w->camera_follow.deadzone_x, w->camera_follow.deadzone_y,
           w->camera_follow.lookahead_x, w->camera_follow.lookahead_y, w->camera_follow.snap_pixels,
           w->camera_follow.viewport_w, w->camera_follow.viewport_h);
}

#if defined(_WIN32)
static int g_win_running;

typedef struct PRLP2DWinProviderState {
    PRLP2DWorld *world;
    PRLP2DHowlundWindow89 howlund;
    HWND hwnd;
} PRLP2DWinProviderState;

static PRLP2DWinProviderState g_win_provider;

static LRESULT CALLBACK prlp2d_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    (void)wp;
    switch (msg) {
    case WM_SIZE:
        if (g_win_provider.world != NULL) {
            int cw;
            int ch;
            cw = (int)LOWORD(lp);
            ch = (int)HIWORD(lp);
            if (cw > 0 && ch > 0) {
                (void)gwc89_set_observed_client_size(&g_win_provider.world->display.window, cw, ch);
                (void)gvc89_set_output_size(&g_win_provider.world->display.video, cw, ch);
                (void)gvc89_apply(&g_win_provider.world->display.video);
                prlp2dp89_set_output_size(&g_win_provider.world->presentation, cw, ch);
            }
        }
        return 0;
    case WM_DESTROY:
        g_win_running = 0;
        g_win_provider.hwnd = NULL;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

static int prlp2d_run_window(PRLP2DWorld *w) {
    gwc89_provider wpv;
    MSG msg;
    double last;
    double now;
    double accum;
    gvc89_rect pr;
    PRLP2DPresentRect89 ppr;
    if (!w) return 0;
    memset(&g_win_provider, 0, sizeof(g_win_provider));
    g_win_provider.world = w;
    prlp2d_howlund89_init(&g_win_provider.howlund);
    if (howm89_backend_is_registered()) {
        if (howm89_library_is_initialized()) howm89_library_shutdown();
        (void)howm89_unregister_backend();
    }
    if (howm89_register_win32_backend(GetModuleHandle(NULL), prlp2d_wndproc,
                                      "PinkRoseLittlePixel2DEngine_HOWLUND89") != HOWM89_OK) return 0;
    if (howm89_library_init() != HOWM89_OK) {
        (void)howm89_unregister_backend();
        return 0;
    }
    memset(&wpv, 0, sizeof(wpv));
    prlp2d_howlund89_make_provider(&g_win_provider.howlund, &wpv);
    prlp2d_display89_set_window_provider(&w->display, &wpv);
    if (!gwc89_create(&w->display.window)) {
        howm89_library_shutdown();
        (void)howm89_unregister_backend();
        return 0;
    }
    g_win_provider.hwnd = (HWND)prlp2d_howlund89_native_handle(&g_win_provider.howlund);
    if (!g_win_provider.hwnd) {
        (void)gwc89_destroy(&w->display.window);
        howm89_library_shutdown();
        (void)howm89_unregister_backend();
        return 0;
    }
    prlp2dp89_set_native_window(&w->presentation, g_win_provider.hwnd);
    prlp2dp89_set_output_size(&w->presentation,
                          w->display.window.observed_client_width,
                          w->display.window.observed_client_height);
    (void)prlp2dp89_switch_backend(&w->presentation, w->presentation.desired_backend);
    w->fb = prlp2dp89_buffer(&w->presentation);
    if (w->display.window.config.center_on_create &&
        w->display.window.config.play_mode == GWC89_MODE_WINDOWED) {
        int cw;
        int ch;
        cw = 0;
        ch = 0;
        if (howm89_window_get_size(prlp2d_howlund89_window(&g_win_provider.howlund), &cw, &ch) == HOWM89_OK &&
            cw > 0 && ch > 0) {
            (void)howm89_window_set_position(prlp2d_howlund89_window(&g_win_provider.howlund),
                                             (GetSystemMetrics(SM_CXSCREEN) - cw) / 2,
                                             (GetSystemMetrics(SM_CYSCREEN) - ch) / 2);
        }
    }
    (void)gvc89_set_output_size(&w->display.video,
                                w->display.window.observed_client_width,
                                w->display.window.observed_client_height);
    (void)gvc89_apply(&w->display.video);
    g_win_running = 1;
    last = prlp2d_now();
    accum = 0.0;
    while (g_win_running) {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        if (!g_win_running || !g_win_provider.hwnd) break;
        now = prlp2d_now();
        accum += now - last;
        last = now;
        while (accum >= 1.0 / 60.0) {
            prlp2d_step_world(w, 0, w->frames);
            accum -= 1.0 / 60.0;
        }
        (void)prlp2dp89_poll_hot_reload(&w->presentation, (unsigned int)w->frames);
        prlp2d_visual_debug_poll(w);
        w->fb = prlp2dp89_buffer(&w->presentation);
        prlp2d_render(w);
        /* Presentation provider owns the framebuffer and the OS present step. */
        {
            pr = w->display.video.presentation;
            ppr.x = pr.x; ppr.y = pr.y; ppr.w = pr.width; ppr.h = pr.height;
            (void)prlp2dp89_present(&w->presentation, &ppr,
                                w->display.video.config.filter_mode == GVC89_FILTER_LINEAR ? PRLP2DP89_FILTER_LINEAR : PRLP2DP89_FILTER_NEAREST);
        }
        Sleep(1);
    }
    prlp2dp89_shutdown(&w->presentation);
    prlp2dp89_set_native_window(&w->presentation, NULL);
    (void)gwc89_destroy(&w->display.window);
    howm89_library_shutdown();
    (void)howm89_unregister_backend();
    return 1;
}
#endif

static int prlp2d_audit_gamemaker_strips(void)
{
    AssetRoute89 *routes;
    SpriteAsset89 *assets;
    ar89_id i;
    unsigned int tested;
    unsigned int frames_total;
    unsigned int failed;
    routes = prlp2d_asset_routes();
    assets = prlp2d_sprite_assets();
    tested = 0U;
    frames_total = 0U;
    failed = 0U;
    if (!routes || !assets) return 0;
    for (i = 0U; i < routes->entry_count; ++i) {
        AR89_Entry *e;
        char clean[AR89_NAME_CAP];
        ar89_u32 expected;
        sa89_id aid;
        sa89_id cid;
        e = &routes->entries[i];
        if (!e->used || e->kind != AR89_KIND_IMAGE) continue;
        expected = 0U;
        if (!ar89_parse_gamemaker_strip_name(e->path, clean, AR89_NAME_CAP, &expected)) continue;
        if (strcmp(e->name, clean) != 0) continue;
        ++tested;
        if (!prlp2d_sprite_stack_resolve_asset(clean, &aid)) {
            ++failed;
            printf("gmstrip FAIL resolve %s -> %s\n", clean, e->path);
            continue;
        }
        cid = sa89_find_clip(assets, aid, "default");
        if (cid == SA89_INVALID_ID || assets->clips[cid].frame_count != (sa89_id)expected) {
            ++failed;
            printf("gmstrip FAIL frames %s expected=%u got=%u\n", clean, (unsigned)expected,
                   cid == SA89_INVALID_ID ? 0U : (unsigned)assets->clips[cid].frame_count);
            continue;
        }
        frames_total += expected;
        printf("gmstrip PASS %-34s frames=%u frame=%dx%d\n", clean, (unsigned)expected,
               (int)assets->frames[assets->clips[cid].first_frame].w,
               (int)assets->frames[assets->clips[cid].first_frame].h);
    }
    printf("gmstrip_audit: strips=%u frames=%u failed=%u\n", tested, frames_total, failed);
    return failed == 0U && tested > 0U;
}


static int prlp2d_audit_sprite_microbridge(void)
{
    static SS89_StaticSprite stat;
    static ImageSequencer89 seqs;
    static RenList89 ren;
    static TileCell89 tiles;
    SpriteVerbsMicroBridge89 *bridge;
    SpriteAsset89 *assets;
    is89_id seq;
    tc89_id atlas;
    const char *ren_text;
    sa89_id aid;
    sa89_id cid;
    int ok;
    bridge = prlp2d_sprite_microbridge();
    assets = prlp2d_sprite_assets();
    if (!bridge || !assets || !bridge->installed) return 0;

    ss89_init(&stat);
    if (!ss89_set_image(&stat, "spr_x_climb_start")) return 0;
    if (!svmb89_register_staticsprite(bridge, "audit_static", "default", &stat, 250U)) return 0;

    is89_init(&seqs);
    seq = is89_sequence_begin(&seqs, "pulse");
    if (seq == IS89_INVALID_ID) return 0;
    if (is89_sequence_add_frame(&seqs, seq, "spr_x_climb_start", 40U) == IS89_INVALID_ID) return 0;
    if (is89_sequence_add_frame(&seqs, seq, "spr_x_climb_start", 60U) == IS89_INVALID_ID) return 0;
    if (!is89_sequence_set_loop(&seqs, seq, IS89_LOOP_FORWARD)) return 0;
    if (!svmb89_register_imagesequence(bridge, "audit_seq", "pulse", &seqs, seq)) return 0;

    rl89_init(&ren);
    ren_text = "image audit_ren blink:\n    frame \"spr_x_climb_start\" for 45\n    frame \"spr_x_climb_start\" for 55\n    repeat\n";
    if (!rl89_parse(&ren, ren_text, (rl89_u32)strlen(ren_text))) return 0;
    if (!svmb89_register_renlist_all(bridge, &ren)) return 0;

    tc89_init(&tiles);
    atlas = tc89_add_atlas(&tiles, "xwalk", "spr_x_walk", 686U, 53U, 49U, 53U, 0U, 0U, 0U, 0U);
    if (atlas == TC89_INVALID_ID) return 0;
    if (!svmb89_register_tile_strip(bridge, "audit_tile", "walk4", &tiles,
                                    atlas, 0U, 0U, 1, 0, 4U, 35U, SA89_LOOP_FORWARD)) return 0;

    ok = 1;
    ok = ok && prlp2d_sprite_stack_execute("audit_target0", "sprite_play", "audit_static:default");
    ok = ok && prlp2d_sprite_stack_execute("audit_target1", "sprite_play", "audit_seq:pulse");
    ok = ok && prlp2d_sprite_stack_execute("audit_target2", "sprite_play", "audit_ren:blink");
    ok = ok && prlp2d_sprite_stack_execute("audit_target3", "sprite_play", "audit_tile:walk4");
    ok = ok && prlp2d_sprite_stack_execute("audit_target4", "sprite_play", "spr_x_walk:default");
    if (!ok) return 0;

    aid = sa89_find_asset(assets, "spr_x_walk");
    if (aid == SA89_INVALID_ID) return 0;
    cid = sa89_find_clip(assets, aid, "default");
    if (cid == SA89_INVALID_ID || assets->clips[cid].frame_count != 14U) return 0;
    aid = sa89_find_asset(assets, "audit_tile");
    if (aid == SA89_INVALID_ID) return 0;
    cid = sa89_find_clip(assets, aid, "walk4");
    if (cid == SA89_INVALID_ID || assets->clips[cid].frame_count != 4U) return 0;

    printf("sprite_microbridge_audit: PASS entries=%u assets=%u clips=%u frames=%u gmstrip_frames=14 tile_frames=4\n",
           (unsigned)bridge->entry_count,
           (unsigned)assets->asset_count,
           (unsigned)assets->clip_count,
           (unsigned)assets->frame_count);
    return 1;
}

static int prlp2d_run_audio_audit(void)
{
    PRLP2DAudioStats89 before_stats;
    PRLP2DAudioStats89 after_stats;
    goldie_audio89_stats mix_stats;
    unsigned int i;
    if (!prlp2d_audio89_ready()) { printf("audio_audit: FAIL not_ready\n"); return 0; }
    prlp2d_audio89_get_stats(&before_stats);
    if (!prlp2d_audio89_play("ui_beep", "ui", 0)) {
        printf("audio_audit: FAIL play error=%s\n", prlp2d_audio89_state()->last_error);
        return 0;
    }
    for (i = 0U; i < 12U; ++i) prlp2d_audio89_service(512U);
    prlp2d_audio89_get_stats(&after_stats);
    goldie_audio89_get_stats(&prlp2d_audio89_state()->audio, &mix_stats);
    printf("audio_audit: PASS backend=%d consoles=%u assets=%u plays=%lu/%lu services=%lu graph_renders=%lu injected=%lu\n",
           goldie_audio89_backend(&prlp2d_audio89_state()->audio),
           goldie_audio89_console_count(&prlp2d_audio89_state()->audio),
           prlp2d_audio89_state()->asset_count, after_stats.play_success, after_stats.play_requests,
           after_stats.services, mix_stats.graph_renders, mix_stats.child_channels_injected);
    return after_stats.play_success > before_stats.play_success && after_stats.play_requests > before_stats.play_requests;
}

static int prlp2d_run_text_audit(PRLP2DWorld *w)
{
    PRLP2DTextStats89 st;
    const char *argv[2];
    if (!w || !prlp2d_text89_ready()) { printf("text_audit: FAIL not_ready\n"); return 0; }
    prlp2d_clear(w, 0xFF101018U);
    if (!prlp2d_text89_draw("TEXT89 AUDIO89", 8, 8, 8, 0xFFFFFFFFUL)) { printf("text_audit: FAIL draw\n"); return 0; }
    argv[0] = "text:audit";
    argv[1] = "SHOW_TEXT_PROVIDER";
    if (!prlp2d_droverb_execute("show", 2, argv)) { printf("text_audit: FAIL droverb_show\n"); return 0; }
    prlp2d_text89_render_displayables();
    (void)prlp2d_write_ppm(w, "build/v644_text_audit.ppm");
    prlp2d_text89_get_stats(&st);
    printf("text_audit: PASS font_loaded=%d raster=%d draws=%lu fallback=%lu font=%lu shows=%lu glyphs=%lu preview=build/v644_text_audit.ppm\n",
           prlp2d_text89_state()->font_loaded, prlp2d_text89_state()->raster_ready, st.draw_calls,
           st.fallback_draw_calls, st.font_draw_calls, st.show_calls, st.glyph_blits);
    return st.draw_calls >= 2UL && st.show_calls >= 1UL;
}

static int prlp2d_run_buster_audit(PRLP2DWorld *w)
{
    int i;
    if (!w) return 0;
    w->scripted_input_mode = PRLP2D_INPUT_BUSTER_AUDIT;
    w->buster_spawned[1] = 0U;
    w->buster_spawned[2] = 0U;
    w->buster_spawned[3] = 0U;
    for (i = 0; i < 300; ++i) prlp2d_step_world(w, 1, i);
    printf("buster_audit: small=%u medium=%u big=%u total=%u charge=%d\n",
           w->buster_spawned[1], w->buster_spawned[2], w->buster_spawned[3],
           w->buster_spawned[1] + w->buster_spawned[2] + w->buster_spawned[3],
           (w->active_actor >= 0 && w->ent[w->active_actor].active) ? w->ent[w->active_actor].buster_charge_frames : -1);
    return w->buster_spawned[1] >= 2U && w->buster_spawned[2] >= 1U && w->buster_spawned[3] >= 1U;
}

int main(int argc, char **argv) {
    static PRLP2DWorld world;
    const char *root;
    const char *preview;
    int frames;
    int headless;
    int sprite_audit;
    int sprite_bridge_audit;
    int buster_audit;
    int audio_audit;
    int text_audit;
    const char *visual_mode_override;
    int i;
    root = "game";
    preview = "build/PinkRoseLittlePixel2DEngine_preview.ppm";
    frames = 240;
    sprite_audit = 0;
    sprite_bridge_audit = 0;
    buster_audit = 0;
    audio_audit = 0;
    text_audit = 0;
    visual_mode_override = NULL;
#if defined(_WIN32)
    /* Default executable behavior on Windows: open the interactive game window.
       Use --headless or --bench for profiler/smoke mode. */
    headless = 0;
#else
    headless = 1;
#endif
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--root") == 0 && i + 1 < argc) root = argv[++i];
        else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) frames = atoi(argv[++i]);
        else if (strcmp(argv[i], "--preview") == 0 && i + 1 < argc) preview = argv[++i];
        else if (strcmp(argv[i], "--window") == 0) headless = 0;
        else if (strcmp(argv[i], "--headless") == 0 || strcmp(argv[i], "--bench") == 0) headless = 1;
        else if (strcmp(argv[i], "--sprite-audit") == 0) sprite_audit = 1;
        else if (strcmp(argv[i], "--sprite-bridge-audit") == 0) sprite_bridge_audit = 1;
        else if (strcmp(argv[i], "--buster-audit") == 0) buster_audit = 1;
        else if (strcmp(argv[i], "--audio-audit") == 0) audio_audit = 1;
        else if (strcmp(argv[i], "--text-audit") == 0) text_audit = 1;
        else if (strcmp(argv[i], "--visual-mode") == 0 && i + 1 < argc) visual_mode_override = argv[++i];
    }
    prlp2d_world_init(&world, root);
    prlp2d_load_main(&world);
    prlp2d_boot_ui_stack(&world);
    if (visual_mode_override != NULL) {
        if (strcmp(visual_mode_override, "withoutsprite") == 0) world.visual_mode = PRLP2D_VISUAL_WITHOUTSPRITE;
        else if (strcmp(visual_mode_override, "withsprite") == 0) world.visual_mode = PRLP2D_VISUAL_WITHSPRITE;
        world.visual_hot_reload = 0;
    }
    if (audio_audit) {
        int audit_ok;
        audit_ok = prlp2d_run_audio_audit();
        prlp2d_world_shutdown(&world);
        return audit_ok ? 0 : 5;
    }
    if (text_audit) {
        int audit_ok;
        audit_ok = prlp2d_run_text_audit(&world);
        prlp2d_world_shutdown(&world);
        return audit_ok ? 0 : 6;
    }
    if (buster_audit) {
        int audit_ok;
        audit_ok = prlp2d_run_buster_audit(&world);
        prlp2d_world_shutdown(&world);
        return audit_ok ? 0 : 4;
    }
    if (sprite_audit) {
        int audit_ok;
        audit_ok = prlp2d_audit_gamemaker_strips();
        prlp2d_world_shutdown(&world);
        return audit_ok ? 0 : 2;
    }
    if (sprite_bridge_audit) {
        int audit_ok;
        audit_ok = prlp2d_audit_sprite_microbridge();
        prlp2d_world_shutdown(&world);
        return audit_ok ? 0 : 3;
    }
#if !defined(_WIN32)
    (void)headless;
#endif
#if defined(_WIN32)
    if (!headless) {
        int ok;
        ok = prlp2d_run_window(&world);
        prlp2d_world_shutdown(&world);
        return ok ? 0 : 1;
    }
#endif
    prlp2d_run_headless(&world, frames, preview);
    prlp2d_world_shutdown(&world);
    return 0;
}
