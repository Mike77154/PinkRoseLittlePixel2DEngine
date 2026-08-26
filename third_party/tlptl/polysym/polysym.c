#include "polysym.h"

void gk_polysym_init(GK_Polysym *ps)
{
    gk_symtab_init(&ps->global_names);
    gk_symtab_init(&ps->local_names);
}
