#include "polysym.h"

void polysym_set(Polysym *poly, int symbol, PolysymKind kind)
{
    poly->symbol = symbol;
    poly->kind = kind;
}
