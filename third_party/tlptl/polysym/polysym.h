#ifndef GK_POLYSYM_H
#define GK_POLYSYM_H

#include "symtab.h"

typedef struct GK_Polysym { GK_Symtab global_names; GK_Symtab local_names; } GK_Polysym;
void gk_polysym_init(GK_Polysym *ps);

#endif
