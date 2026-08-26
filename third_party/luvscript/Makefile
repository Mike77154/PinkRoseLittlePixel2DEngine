CC ?= cc
CFLAGS ?= -std=c89 -pedantic -Wall -Wextra -Werror -Iinclude
AR ?= ar
ARFLAGS ?= rcs

SRC = src/luv_alloc.c src/luv_api.c src/luv_arena.c src/luv_ast.c src/luv_build.c src/luv_builtins.c \
      src/luv_bytecode.c src/luv_common.c src/luv_compiler.c src/luv_config.c src/luv_error.c \
      src/luv_io.c src/luv_ir.c src/luv_lexer.c src/luv_opcodes.c src/luv_parser.c \
      src/luv_polysym.c src/luv_program.c src/luv_registry.c src/luv_runtime.c src/luv_semantics.c \
      src/luv_span.c src/luv_stdlib.c src/luv_store.c src/luv_stream.c src/luv_symtab.c \
      src/luv_token.c src/luv_transpiler.c src/luv_types.c src/luv_util.c src/luv_value.c \
      src/luv_vm.c src/luv_warper.c
OBJ = $(SRC:src/%.c=build/%.o)

all: build/libluvscript.a build/luv_cli build/example_host

build:
	mkdir -p build

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build/libluvscript.a: $(OBJ)
	$(AR) $(ARFLAGS) $@ $(OBJ)

build/luv_cli: cli/luv_cli.c build/libluvscript.a | build
	$(CC) $(CFLAGS) cli/luv_cli.c build/libluvscript.a -o $@

build/example_host: examples/host_main.c build/libluvscript.a | build
	$(CC) $(CFLAGS) examples/host_main.c build/libluvscript.a -o $@

test: all
	./build/example_host
	./build/luv_cli --check tests/smoke.luv
	./build/luv_cli --bytecode tests/smoke.luv >/dev/null
	./build/luv_cli --c89 tests/smoke.luv >/dev/null
	./build/luv_cli --run tests/v2_features.luv >/dev/null

clean:
	rm -rf build/*.o build/*.a build/luv_cli build/example_host

.PHONY: all test clean
