CC      = gcc
CFLAGS  = -std=c89 -pedantic -Wall -Wextra -Werror \
    -Icommon \
    -Iconfig \
    -Ispan \
    -Ierror \
    -Iutil \
    -Istream \
    -Iarena \
    -Ialloc \
    -Isymtab \
    -Ipolysym \
    -Itoken \
    -Ivalue \
    -Itypes \
    -Ilexer \
    -Iparser \
    -Iast \
    -Iprogram \
    -Isemantics \
    -IIR \
    -Icompiler \
    -Iopcodes \
    -Ibytecode \
    -Iruntime \
    -IVM \
    -Istore \
    -Iregistry \
    -Ibuilt-ins \
    -Istdlib \
    -ITranspiler \
    -IAPI \
    -Iio \
    -Iwarper
LDFLAGS =

SRC = \
    config/config.c \
    span/span.c \
    error/error.c \
    util/util.c \
    stream/stream.c \
    arena/arena.c \
    alloc/alloc.c \
    symtab/symtab.c \
    polysym/polysym.c \
    token/token.c \
    value/value.c \
    types/types.c \
    lexer/lexer.c \
    io/io.c \
    ast/ast.c \
    program/program.c \
    parser/parser.c \
    semantics/semantics.c \
    IR/ir.c \
    compiler/compiler.c \
    bytecode/bytecode.c \
    runtime/runtime.c \
    VM/vm.c \
    store/store.c \
    registry/registry.c \
    built-ins/builtins.c \
    stdlib/cpl_stdlib.c \
    Transpiler/transpiler.c \
    API/cpl_api.c \
    warper/warper.c \
    CLI/main.c

OBJ = $(SRC:.c=.o)

all: cplvm

cplvm: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ) $(LDFLAGS)

clean:
	rm -f $(OBJ) cplvm

.PHONY: all clean
