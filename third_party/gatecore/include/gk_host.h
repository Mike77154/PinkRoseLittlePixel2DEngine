#ifndef GK_HOST_H
#define GK_HOST_H

#include "gk_gate.h"

typedef struct GK_Context GK_Context;

typedef void (*GK_HostGateFn)(GK_Context *ctx, const GK_Gate *gate, const GK_GateResult *result, void *user);
typedef void (*GK_HostTextFn)(GK_Context *ctx, const char *text, void *user);
typedef void (*GK_HostNameFn)(GK_Context *ctx, const char *name, void *user);

typedef struct GK_Host
{
    GK_HostGateFn on_gate_pass;
    GK_HostGateFn on_gate_block;
    GK_HostTextFn on_message;
    GK_HostNameFn on_sound;
    GK_HostNameFn on_anim;
    GK_HostNameFn on_room_pending;
    void *user;
} GK_Host;

void gk_host_init(GK_Host *host);

#endif
