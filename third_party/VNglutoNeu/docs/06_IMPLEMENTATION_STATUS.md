# VNglutoNeu — Estado del esqueleto

## Ya implementado

- lexer lineal
- parser lineal
- AST lineal
- symtab + arena
- seed de aliases canónicos + históricos
- transpiler AST -> IR
- VM con ejecución básica de:
  - `LABEL`, `JUMP`, `CALL`, `RETURN`, `END`
  - `SAY`, `NARRATE`
  - `SCENE/BACKGROUND`
  - `SHOW/HIDE` family como logging visual
  - `BGM/SFX/VOICE` family como logging audio
  - `SET` family básico
  - `NATIVE/HOSTCALL` por punteros

## Todavía a industrializar

- evaluación real de expresiones para `IF/SWITCH/WHILE`
- parser estructural por indentación y bloques anidados completos
- serialización binaria portable de bytecode
- validación semántica profunda por statement family
- scheduler de audio/visual avanzado
- save/load real
- frontend de assets y layers real
- macro expander completo
- profile loader desde archivos externos

## Importante

Este bundle ya **compila** y corre ejemplos, pero todavía es un **esqueleto serio / phase-0**:
sirve para fijar el canon, probar aliases, demostrar el flujo C89 sin malloc, y dejar el terreno listo para endurecer el compilador.
