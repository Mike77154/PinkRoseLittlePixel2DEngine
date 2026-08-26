# VNglutoNeu — IR, bytecode y opcodes

## Forma canónica

```c
typedef struct VngnInsn {
    VngnOpcode op;
    int arg0_sym;
    int arg1_sym;
    long imm0;
    int line;
} VngnInsn;
```

## Imagen de programa

```c
typedef struct VngnProgram {
    VngnInsn code[VNGN_MAX_PROGRAM_INSNS];
    int count;
    VngnLabelInfo labels[VNGN_MAX_LABELS];
    int label_count;
} VngnProgram;
```

## Qué guarda cada campo

- `op`: opcode canónico
- `arg0_sym`: símbolo principal; en la práctica suele ser raw-args o label-id
- `arg1_sym`: símbolo secundario; el esqueleto lo usa sobre todo para `NATIVE/HOSTCALL`
- `imm0`: inmediato numérico reservado
- `line`: línea fuente para debug

## Ejemplo de lowering

```txt
bind statement "bgload" => BACKGROUND
label start:
bgload "hospital_hall"
goto ronda
```

Se normaliza a algo conceptualmente equivalente a:

```txt
LABEL      start
BACKGROUND "hospital_hall"
JUMP       ronda
```

## OpSet

El catálogo actual trae **144 opcodes canónicos**.

Consulta la lista completa en:

- `docs/01_STATEMENT_CATALOG.md`
- `src/vngn_catalog.h`
