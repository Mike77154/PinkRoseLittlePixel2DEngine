#ifndef PRLP2D_FLUIDUM_SERVICES_H
#define PRLP2D_FLUIDUM_SERVICES_H

#include "actor_system89.h"
#include "equipment_system89.h"
#include "var_runtime89.h"
#include "invariantSpecialoperations_89.h"
#include "condor_evact89.h"
#include "scanemu89/scanemu89.h"
#include "gfaction89.h"
#include "cm89.h"
#include "thing_system89.h"
#include "geder_truth_gate.h"
#include "conf_total.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PRLP2DFS_SERVICE_COUNT 15
#define PRLP2DFS_EVENT_TICK 1
#define PRLP2DFS_EVENT_BOOT 2
#define PRLP2DFS_EVENT_SHUTDOWN 3
#define PRLP2DFS_THING_IDENTITY_ISOLATED 1

void prlp2d_fluidum_services_init(void);
void prlp2d_fluidum_services_tick(unsigned long frame);
void prlp2d_fluidum_services_shutdown(void);
int prlp2d_fluidum_services_ready(void);
int prlp2d_fluidum_services_ready_count(void);
const char *prlp2d_fluidum_services_status(void);

int prlp2d_fluidum_actor_sync(int actor_id, unsigned long owner_entity_key,
                          unsigned long user_ref, int alive, int visible,
                          long x, long y, long z);
AS89_System *prlp2d_fluidum_actor_system(void);
EQ89_System *prlp2d_fluidum_equipment_system(void);
vr89_runtime *prlp2d_fluidum_var_runtime(void);
cea89_context *prlp2d_fluidum_condor(void);
scanemu_ctx *prlp2d_fluidum_scanemu(void);
iso89_context *prlp2d_fluidum_invariants(void);
GFA_World *prlp2d_fluidum_factions(void);
cm89_manager *prlp2d_fluidum_classes(void);
TS89_System *prlp2d_fluidum_things_isolated(void);
int prlp2d_fluidum_thing_identity_mode(void);
GEDER_Pipeline *prlp2d_fluidum_truth_pipeline(void);
conf_ctx_t *prlp2d_fluidum_config(void);

#ifdef __cplusplus
}
#endif

#endif
