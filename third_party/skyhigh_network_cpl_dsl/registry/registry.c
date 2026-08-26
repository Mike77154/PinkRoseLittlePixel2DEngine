#include "registry.h"

void registry_init(Registry *registry)
{
    registry->count = 0;
}

int registry_add(Registry *registry, int name_sym, int tag)
{
    if (registry->count >= CPL_REGISTRY_MAX) {
        return 0;
    }
    registry->entries[registry->count].name_sym = name_sym;
    registry->entries[registry->count].tag = tag;
    ++registry->count;
    return 1;
}

int registry_find(const Registry *registry, int name_sym)
{
    int i;
    for (i = 0; i < registry->count; ++i) {
        if (registry->entries[i].name_sym == name_sym) {
            return i;
        }
    }
    return -1;
}
