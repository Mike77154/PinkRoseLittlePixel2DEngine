CC ?= gcc
CFLAGS ?= -std=c89 -pedantic -Wall -Wextra -Iinclude
AR ?= ar
ARFLAGS ?= rcs

CORE_SRC = \
	src/atln_types.c \
	src/atln_arena.c \
	src/atln_token.c \
	src/atln_lexer.c \
	src/atln_value.c \
	src/atln_symtab.c \
	src/atln_ast.c \
	src/atln_registry.c \
	src/atln_parser.c \
	src/atln_semantics.c \
	src/atln_ir.c \
	src/atln_bytecode.c \
	src/atln_program.c \
	src/atln_transpiler.c \
	src/atln_runtime.c \
	src/atln_vm.c \
	src/atln_warper.c \
	src/atln_expr.c \
	src/atln_params.c \
	src/atln_replace.c \
	src/atln_predict.c \
	src/atln_matrix.c \
	src/atln_contains.c \
	src/atln_transition.c \
	src/atln_spline.c \
	src/atln_render.c \
	src/atln_build.c

CORE_OBJ = $(CORE_SRC:.c=.o)

all: libatln.a atln_demo atln

libatln.a: $(CORE_OBJ)
	$(AR) $(ARFLAGS) $@ $(CORE_OBJ)

atln_demo: libatln.a examples/demo_host.c
	$(CC) $(CFLAGS) examples/demo_host.c libatln.a -o $@

atln: libatln.a cli/atln_cli.c
	$(CC) $(CFLAGS) cli/atln_cli.c libatln.a -o $@

clean:
	rm -f $(CORE_OBJ) libatln.a atln_demo atln

check-core-policy:
	! grep -R "malloc\\|realloc\\|free\\|<stdio.h>\\|double\\|float" include/atln src

.PHONY: all clean check-core-policy
