#include "builtins.h"

void gk_builtins_register_all(GK_RuntimeRegistry *registry)
{
    gk_runtime_register_default_bindings(registry);
}
