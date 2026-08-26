#ifndef ATLN_PREDICT_H
#define ATLN_PREDICT_H

#include "atln_program.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_PredictCallbacks {
    void *user;
    ATLN_Result (*value)(void *user, ATLN_Value value);
    ATLN_Result (*expr)(void *user, ATLN_Value value);
    ATLN_Result (*property)(void *user, ATLN_Span property_name, ATLN_Value value);
    ATLN_Result (*function_call)(void *user, ATLN_Value value);
    ATLN_Result (*child)(void *user, ATLN_Value value);
    ATLN_Result (*contains_entry)(void *user, int entry_pc);
    ATLN_Result (*transform_ref)(void *user, ATLN_Value value);
} ATLN_PredictCallbacks;

typedef struct ATLN_PredictStats {
    int value_count;
    int expr_count;
    int child_count;
    int property_count;
    int function_count;
    int contains_count;
    int transform_count;
} ATLN_PredictStats;

void atln_predict_stats_clear(ATLN_PredictStats *stats);
ATLN_Result atln_predict_program(const ATLN_Program *program, const ATLN_PredictCallbacks *callbacks, ATLN_PredictStats *stats);
ATLN_Result atln_predict_transform(const ATLN_Program *program, const ATLN_TransformInfo *transform, const ATLN_PredictCallbacks *callbacks, ATLN_PredictStats *stats, int budget);

#ifdef __cplusplus
}
#endif

#endif
