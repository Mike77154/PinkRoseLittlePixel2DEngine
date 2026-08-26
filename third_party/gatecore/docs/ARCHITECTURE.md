# Arquitectura GateCore

```text
include/gatecore.h
├── gk_config.h      capacidades fijas
├── gk_types.h       tipos base C89
├── gk_common.h      utilidades sin heap
├── gk_error.h       error simple
├── gk_value.h       bool/int/text
├── gk_store.h       inventario, flags, vars
├── gk_gate.h        definición de puertas, requisitos y efectos
├── gk_host.h        callbacks hacia engine
└── gk_context.h     runtime completo
```

## Flujo

```text
input / trigger / collision
        ↓
gk_context_eval_gate(ctx, gate_name)
        ↓
gk_gate_check(requirements)
        ↓
┌───────────────┬────────────────┐
│ passed        │ blocked        │
├───────────────┼────────────────┤
│ on_pass       │ on_block       │
│ pending_room  │ message        │
│ sound         │ sound          │
│ anim          │ callbacks      │
│ callbacks     │                │
└───────────────┴────────────────┘
```

## Lo que se removió del preview TLPTL

```text
TLPTL frontend removido
├── token
├── lexer
├── parser
├── AST
├── IR
├── bytecode file format
├── VM de instrucciones textuales
├── CLI
└── ejemplos .tlptl
```

## Lo que quedó

```text
GateCore
├── puerta
├── estado
├── requisito
├── efecto
├── contexto
├── store
├── resultado
└── callbacks host
```
