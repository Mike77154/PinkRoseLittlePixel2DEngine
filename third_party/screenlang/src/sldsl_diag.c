#include "sldsl_internal.h"

void sldsl_diag_init(SlDslDiagList *diags)
{
    if (diags == 0) return;
    sldsl_zero(diags, (int)sizeof(*diags));
}

void sldsl_diag_add(SlDslDiagList *diags, int level, int line, int column, const char *message)
{
    int i;
    if (diags == 0 || message == 0) return;
    if (diags->diag_count >= SLDSL_MAX_DIAGS) return;
    i = diags->diag_count;
    ++diags->diag_count;
    diags->diags[i].level = level;
    diags->diags[i].line = line;
    diags->diags[i].column = column;
    sldsl_copy(diags->diags[i].message, SLDSL_TEXT_SIZE, message);
    if (level == SLDSL_DIAG_ERROR) ++diags->error_count;
    if (level == SLDSL_DIAG_WARNING) ++diags->warning_count;
}

void sldsl_dump_diags(const SlDslDiagList *diags, SlDslEmitFn emit, void *user)
{
    int i;
    const char *kind;
    if (diags == 0) return;
    for (i = 0; i < diags->diag_count; ++i) {
        kind = "info";
        if (diags->diags[i].level == SLDSL_DIAG_WARNING) kind = "warning";
        if (diags->diags[i].level == SLDSL_DIAG_ERROR) kind = "error";
        sldsl_emit(emit, user, kind);
        sldsl_emit(emit, user, ":");
        sldsl_emit_int(emit, user, diags->diags[i].line);
        sldsl_emit(emit, user, ":");
        sldsl_emit_int(emit, user, diags->diags[i].column);
        sldsl_emit(emit, user, ": ");
        sldsl_emit(emit, user, diags->diags[i].message);
        sldsl_emit_lf(emit, user);
    }
}
