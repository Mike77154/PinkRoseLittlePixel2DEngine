# VNglutoNeu — API de bindings por punteros

## Objetivo

Separar dos cosas:

1. **Alias de script** → opcode canónico
2. **Nombre nativo** → puntero a función C

## API principal

```c
int vngn_api_bind_statement_alias(
    VngnBindings *bindings,
    VngnSymtab *symtab,
    VngnArena *arena,
    const char *alias,
    VngnOpcode op
);

int vngn_api_bind_native_name(
    VngnBindings *bindings,
    VngnSymtab *symtab,
    VngnArena *arena,
    const char *name,
    VngnNativeFn fn,
    void *user
);
```

## Tipo de callback nativo

```c
typedef int (*VngnNativeFn)(struct VngnVm *vm, const char *args, void *user);
```

## Ejemplo

```c
static int host_inventory(struct VngnVm *vm, const char *args, void *user)
{
    (void)vm; (void)user;
    printf("[inventory] %s\n", args);
    return VNGN_OK;
}

vngn_api_bind_statement_alias(&bindings, &symtab, &arena, "inventory", VNGN_OP_NATIVE);
vngn_api_bind_native_name(&bindings, &symtab, &arena, "open_inventory", host_inventory, NULL);
```

Script:

```txt
inventory open_inventory "cabinet_a"
```

## Override policy

La tabla de aliases se recorre de atrás hacia adelante, así que el último binding gana.
Eso permite:

- perfiles por dialecto
- overrides por proyecto
- renombres delirantes por route o toolchain
