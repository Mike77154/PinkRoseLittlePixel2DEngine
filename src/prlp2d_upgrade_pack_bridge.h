#ifndef PRLP2D_UPGRADE_PACK_BRIDGE_H
#define PRLP2D_UPGRADE_PACK_BRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*PRLP2DUP_LogFn)(void *user, const char *text);
typedef void (*PRLP2DUP_SetIntFn)(void *user, const char *key, long value);
typedef void (*PRLP2DUP_SetStrFn)(void *user, const char *key, const char *value);

typedef struct PRLP2DUP_HostTag {
    void *user;
    PRLP2DUP_LogFn log;
    PRLP2DUP_SetIntFn set_int;
    PRLP2DUP_SetStrFn set_str;
} PRLP2DUP_Host;

typedef struct PRLP2DUP_DrawApiTag {
    void *user;
    void (*draw_rect)(void *user, int x, int y, int w, int h, unsigned long rgb);
    void (*draw_frame)(void *user, int x, int y, int w, int h, unsigned long rgb);
    void (*draw_text)(void *user, int x, int y, const char *text, unsigned long rgb);
    void (*draw_line)(void *user, int x1, int y1, int x2, int y2, unsigned long rgb);
} PRLP2DUP_DrawApi;

void prlp2d_upgrade_pack_init(const PRLP2DUP_Host *host);
void prlp2d_upgrade_pack_input(int pause_open, int up_press, int down_press, int left_press, int right_press, int accept_press, int cancel_press);
void prlp2d_upgrade_pack_set_player_pose(int x, int y, int w, int h, int direction_deg);
void prlp2d_upgrade_pack_set_zombie_pose(int zombie_id, int x, int y, int w, int h, int direction_deg);
int prlp2d_upgrade_pack_collect_nearest(void);
int prlp2d_upgrade_pack_vision_detected(void);
int prlp2d_upgrade_pack_vision_suspicion(void);
int prlp2d_upgrade_pack_fire_projectile(int owner_id, int type_id, int x, int y, int speed, int direction_deg, int damage, int life);
int prlp2d_upgrade_pack_gatecore_ready(void);
const char *prlp2d_upgrade_pack_gatecore_message(void);
const char *prlp2d_upgrade_pack_gatecore_pending_room(void);

typedef struct PRLP2DUP_ProjectileViewTag {
    int id; int owner_id; int type_id; int x; int y; int w; int h; int damage;
} PRLP2DUP_ProjectileView;

int prlp2d_upgrade_pack_projectile_count(void);
int prlp2d_upgrade_pack_projectile_view(int active_index, PRLP2DUP_ProjectileView *out_view);
void prlp2d_upgrade_pack_release_projectile(int projectile_id);
void prlp2d_upgrade_pack_set_vision_debug(int enabled);
int prlp2d_upgrade_pack_get_vision_debug(void);
void prlp2d_upgrade_pack_tick(unsigned long frame);
void prlp2d_upgrade_pack_render(const PRLP2DUP_DrawApi *draw);
void prlp2d_upgrade_pack_render_hud_bars(const PRLP2DUP_DrawApi *draw, int hp, int max_hp, int weapon_energy, int pickups);
void prlp2d_upgrade_pack_render_menu_overlay(const PRLP2DUP_DrawApi *draw);
void prlp2d_upgrade_pack_shutdown(void);
int prlp2d_upgrade_pack_ready(void);
int prlp2d_upgrade_pack_ready_count(void);
const char *prlp2d_upgrade_pack_status(void);

#ifdef __cplusplus
}
#endif

#endif
