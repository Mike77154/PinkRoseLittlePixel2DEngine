#ifndef ATLN_WARPER_H
#define ATLN_WARPER_H

#include "atln_runtime.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef ATLN_Fixed (*ATLN_WarperFn)(ATLN_Fixed t);

typedef struct ATLN_WarperEntry {
    const char *name;
    ATLN_WarperFn fn;
} ATLN_WarperEntry;

ATLN_Fixed atln_warper_apply_builtin(ATLN_Span name, ATLN_Fixed t);
ATLN_WarperFn atln_warper_find_builtin(ATLN_Span name);
ATLN_Fixed atln_warper_pause(ATLN_Fixed t);
ATLN_Fixed atln_warper_instant(ATLN_Fixed t);
ATLN_Fixed atln_warper_linear(ATLN_Fixed t);
ATLN_Fixed atln_warper_ease(ATLN_Fixed t);
ATLN_Fixed atln_warper_easein(ATLN_Fixed t);
ATLN_Fixed atln_warper_easeout(ATLN_Fixed t);
ATLN_Fixed atln_warper_ease_back(ATLN_Fixed t);
ATLN_Fixed atln_warper_ease_bounce(ATLN_Fixed t);
ATLN_Fixed atln_warper_ease_circ(ATLN_Fixed t);
ATLN_Fixed atln_warper_ease_cubic(ATLN_Fixed t);
ATLN_Fixed atln_warper_ease_elastic(ATLN_Fixed t);
ATLN_Fixed atln_warper_ease_expo(ATLN_Fixed t);
ATLN_Fixed atln_warper_ease_quad(ATLN_Fixed t);
ATLN_Fixed atln_warper_ease_quart(ATLN_Fixed t);
ATLN_Fixed atln_warper_ease_quint(ATLN_Fixed t);
ATLN_Fixed atln_warper_easein_back(ATLN_Fixed t);
ATLN_Fixed atln_warper_easein_bounce(ATLN_Fixed t);
ATLN_Fixed atln_warper_easein_circ(ATLN_Fixed t);
ATLN_Fixed atln_warper_easein_cubic(ATLN_Fixed t);
ATLN_Fixed atln_warper_easein_elastic(ATLN_Fixed t);
ATLN_Fixed atln_warper_easein_expo(ATLN_Fixed t);
ATLN_Fixed atln_warper_easein_quad(ATLN_Fixed t);
ATLN_Fixed atln_warper_easein_quart(ATLN_Fixed t);
ATLN_Fixed atln_warper_easein_quint(ATLN_Fixed t);
ATLN_Fixed atln_warper_easeout_back(ATLN_Fixed t);
ATLN_Fixed atln_warper_easeout_bounce(ATLN_Fixed t);
ATLN_Fixed atln_warper_easeout_circ(ATLN_Fixed t);
ATLN_Fixed atln_warper_easeout_cubic(ATLN_Fixed t);
ATLN_Fixed atln_warper_easeout_elastic(ATLN_Fixed t);
ATLN_Fixed atln_warper_easeout_expo(ATLN_Fixed t);
ATLN_Fixed atln_warper_easeout_quad(ATLN_Fixed t);
ATLN_Fixed atln_warper_easeout_quart(ATLN_Fixed t);
ATLN_Fixed atln_warper_easeout_quint(ATLN_Fixed t);

#ifdef __cplusplus
}
#endif

#endif
