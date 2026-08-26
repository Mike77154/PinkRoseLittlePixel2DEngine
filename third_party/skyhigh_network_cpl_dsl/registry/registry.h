#ifndef CPL_REGISTRY_H
#define CPL_REGISTRY_H

#define CPL_REGISTRY_MAX 32

typedef struct RegistryEntry {
    int name_sym;
    int tag;
} RegistryEntry;

typedef struct Registry {
    RegistryEntry entries[CPL_REGISTRY_MAX];
    int count;
} Registry;

void registry_init(Registry *registry);
int registry_add(Registry *registry, int name_sym, int tag);
int registry_find(const Registry *registry, int name_sym);

#endif
