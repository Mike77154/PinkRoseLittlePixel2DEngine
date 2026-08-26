# VNglutoNeu

Superset marrano de statements para VN, con **DSL bindeable**, **C89 sin `malloc`**, **IR canónico**, **VM**, **bytecode-image**, **symtab**, **arena**, **CLI**, **transpiler** y un catálogo de **144 opcodes canónicos**.

## Qué trae

- catálogo de statements: `docs/01_STATEMENT_CATALOG.md`
- sintaxis y DSL: `docs/02_DSL_SYNTAX.md`
- arquitectura C89: `docs/03_C89_ARCHITECTURE.md`
- IR y bytecode: `docs/04_IR_BYTECODE.md`
- bindings por punteros / API: `docs/05_BINDINGS_API.md`
- estado del esqueleto: `docs/06_IMPLEMENTATION_STATUS.md`
- nota de procedencia: `docs/07_PROVENANCE_NOTE.md`
- ejemplos mezclando dialectos: `examples/`

## Idea central

```txt
cualquier dialecto / alias / spelling histórico
    -> bind statement
    -> opcode canónico
    -> IR
    -> bytecode image
    -> VM
```

## Compilar

```bash
make
```

## Usar

```bash
./bin/vngn --tokens examples/vngn_monster.vngn
./bin/vngn --ast    examples/vngn_monster.vngn
./bin/vngn --ir     examples/vngn_monster.vngn
./bin/vngn --run    examples/vngn_monster.vngn
```

## Árbol

```txt
VNglutoNeu/
  Makefile
  README.md
  docs/
  dialects/
  examples/
  src/
```

## Highlights

- **sin malloc**: todo con arena + buffers fijos
- **bindings por punteros**: natives/hostcalls desde C
- **renombrable**: alias table resuelta antes de VM
- **multi-dialecto**: Ren'Py-ish, KAG-ish, VNDS-ish, VNS-ish
- **separable**: frontend libre, backend canónico

## Ejemplo rápido

```txt
bind statement "bgload" => BACKGROUND
bind statement "setimg" => SPRITE
bind statement "goto" => JUMP

label start:
bgload "hall"
setimg "monika" at left
say "Monika" "Ya quedó todo bindeadísimo."
goto next

label next:
end
```

## Nota

El catálogo es deliberadamente **superset de diseño**.
El esqueleto C89 incluido compila y ejecuta ejemplos, pero varias familias avanzadas aún están en modo logging / stub mientras se endurece el compilador.
