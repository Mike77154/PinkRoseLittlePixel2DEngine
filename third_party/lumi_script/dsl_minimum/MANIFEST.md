# DSL minimum manifest

This package exposes each required layer as a separate C89 module.

```txt
token
symtab
polysym
config
lexer
parser
ast
bytecode
VM
runtime
CLI
IR
Transpiler
arena
alloc
program
warper
types
registry
common
build
API
stdlib propia
compiler
span
util
io
error
stream
value
store
semantics
opcodes
built-ins
```

The public headers live in `include/` and implementations live in `src/`.
