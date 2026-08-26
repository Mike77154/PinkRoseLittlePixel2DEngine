#include "sldsl_internal.h"

void sldsl_polysym_set(SlDslPolySym *poly, int symbol_index, int primary_kind, int alt_kind, int payload)
{
    if (poly == 0) return;
    poly->symbol_index = symbol_index;
    poly->primary_kind = primary_kind;
    poly->alt_kind = alt_kind;
    poly->payload = payload;
}
