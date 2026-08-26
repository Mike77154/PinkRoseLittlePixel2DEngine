# Changelog

## 0.3.0

- Agregado el addendum DSL minimum: `span`, `util`, `io`, `error`, `stream`, `store`, `semantics`, `opcodes` y `built-ins`.
- Separado el enum de opcodes y sus helpers hacia el módulo `opcodes`.
- Enrutado el estado de variables del runtime por `store`.
- El compiler ahora ejecuta `semantics` antes de bajar a IR y bytecode.
- `stdlib` delega primitives de VM/comandos al módulo `built-ins`.
- Agregado `tests/test_lumi_minimum.c`.
- Mantiene build C89 estricto.

## 0.2.0

- Separación base por módulos.
- Parser con modo forgiving y strict.
- Symtab para bloques, eventos y variables.
- Polysym para resolución de comandos por firma.
- Value/type system con fixed point Q16.16.
- Arena y allocador de slots sobre memoria acotada.
- IR lineal y bytecode estructurado.
- VM con saltos, llamadas, wait, set, if, while, repeat, return y go.
- Runtime hosteable con registry de comandos.
- Stdlib propia inicial para UI/script.
- Compiler pipeline completo.
- Transpiler canónico, IR y bytecode.
- Warper para swap/hot reload de programas preservando estado opcionalmente.
- API de workspace lista para hosts con memoria acotada.
- CLI orquestador.
