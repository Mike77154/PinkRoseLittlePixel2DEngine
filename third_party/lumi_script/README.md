# Lumi Script DSL Minimum C89

Núcleo Lumi Script `0.3.0`, reorganizado como DSL mínimo completo y compilable en C89 estricto.

## Reglas base

- C89 estricto.
- Memoria acotada mediante buffers y structs propios.
- Sin asignación dinámica del runtime.
- Números reales mediante fixed point Q16.16.
- Capacidades configurables en `include/lumi_config.h`.

## Módulos incluidos

```txt
common      config      token       span        util
stream      io          error       lexer       parser
ast         semantics   symtab      polysym     types
value       store       arena       alloc       registry
IR          opcodes     bytecode    VM          runtime
built-ins   stdlib      compiler    transpiler  program
warper      build       API         CLI
```

## Layout

```txt
include/    headers públicos por módulo
src/        implementación por módulo
docs/       mapas del estándar y arquitectura
tests/      smoke test y DSL minimum test
examples/   host mínimo
build/      scripts de build
```

## Pipeline

```txt
source
  -> stream/io
  -> lexer
  -> token/span
  -> parser
  -> ast
  -> semantics/symtab/types/value
  -> IR
  -> opcodes/bytecode
  -> VM/runtime/store
  -> built-ins/stdlib/registry
  -> API/CLI/transpiler
```

## Build rápido

```sh
make clean
make
make test
```

## Ejemplo Lumi

```txt
app Demo
scene Main
begin
  let ready = true
  show text "hola"
  if ready then button "Ir" -> go Next
end

scene Next
begin
  show text "adios"
end
```

Consulta `docs/DSL_MINIMUM.md` para el mapa completo contra el estándar pedido.
