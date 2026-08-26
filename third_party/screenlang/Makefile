CC ?= cc
AR ?= ar
CFLAGS ?= -std=c89 -Wall -Wextra -pedantic -Iinclude -Isrc
ARFLAGS ?= rcs

LIB_SRCS = \
 src/sldsl_api.c \
 src/sldsl_token.c \
 src/sldsl_bytecode.c \
 src/sldsl_polysym.c \
 src/sldsl_symtab.c \
 src/sldsl_lexer.c \
 src/sldsl_parser.c \
 src/sldsl_semantics.c \
 src/sldsl_common.c \
 src/sldsl_ast.c \
 src/sldsl_vm.c \
 src/sldsl_runtime.c \
 src/sldsl_transpiler.c \
 src/sldsl_alloc.c \
 src/sldsl_arena.c \
 src/sldsl_io.c \
 src/sldsl_opcodes.c \
 src/sldsl_bind.c \
 src/sldsl_internal.c \
 src/sldsl_span.c \
 src/sldsl_types.c \
 src/sldsl_registry.c \
 src/sldsl_warper.c \
 src/sldsl_build.c \
 src/sldsl_value.c \
 src/sldsl_program.c \
 src/sldsl_diag.c \
 src/sldsl_dump.c \
 src/sldsl_execute.c \
 src/sldsl_action.c \
 src/sldsl_style.c \
 src/sldsl_layout.c \
 src/sldsl_cooker.c \
 src/sldsl_string.c \
 src/sldsl_public.c \
 src/sldsl_fuzz.c

LIB_OBJS = $(LIB_SRCS:.c=.o)
CLI_OBJ = src/sldsl_cli.o

all: libsldsl.a sldsl_cli

libsldsl.a: $(LIB_OBJS)
	$(AR) $(ARFLAGS) $@ $(LIB_OBJS)

sldsl_cli: libsldsl.a $(CLI_OBJ)
	$(CC) $(CFLAGS) -o $@ $(CLI_OBJ) libsldsl.a

examples/fake_renderer: libsldsl.a examples/fake_renderer.c
	$(CC) $(CFLAGS) -o $@ examples/fake_renderer.c libsldsl.a

clean:
	rm -f $(LIB_OBJS) $(CLI_OBJ) libsldsl.a sldsl_cli examples/fake_renderer

test: all examples/fake_renderer
	./sldsl_cli examples/demo.screen > examples/demo.out.txt 2> examples/demo.err.txt
	./sldsl_cli --strict examples/invalid.screen > examples/invalid.out.txt 2> examples/invalid.err.txt || true
	./sldsl_cli --decl examples/declarative.screen > examples/declarative.out.txt 2> examples/declarative.err.txt
	./sldsl_cli --decl examples/invalid_decl.screen > examples/invalid_decl.out.txt 2> examples/invalid_decl.err.txt || true
	./sldsl_cli --compile-only --auto examples/hud.screen
	./sldsl_cli --renpy-subset --compile-only examples/renpy_subset_v0_4.screen
	./sldsl_cli --renpy-subset --ui-run examples/renpy_subset_v0_4.screen > examples/renpy_subset_v0_4.out.txt
	./sldsl_cli --renpy-subset --compile-only examples/renpy_subset_v0_5.screen
	./sldsl_cli --renpy-subset --ui-run examples/renpy_subset_v0_5.screen > examples/renpy_subset_v0_5.out.txt
	./sldsl_cli --renpy-subset --styles examples/renpy_subset_v0_5.screen > examples/renpy_subset_v0_5.styles.txt
	./sldsl_cli --renpy-subset --layout examples/renpy_subset_v0_5.screen > examples/renpy_subset_v0_5.layout.txt
	./sldsl_cli --renpy-subset --cook examples/renpy_subset_v0_5.sld5 --compile-only examples/renpy_subset_v0_5.screen
	./sldsl_cli --renpy-subset --compile-only examples/invalid_python_v0_4.screen > examples/invalid_python_v0_4.out.txt 2> examples/invalid_python_v0_4.err.txt || true
	./sldsl_cli --renpy-subset --compile-only examples/invalid_action_v0_4.screen > examples/invalid_action_v0_4.out.txt 2> examples/invalid_action_v0_4.err.txt || true
	./sldsl_cli --renpy-subset --compile-only examples/invalid_condition_v0_4.screen > examples/invalid_condition_v0_4.out.txt 2> examples/invalid_condition_v0_4.err.txt || true
	./sldsl_cli --fuzz 8 > examples/fuzz.out.txt
	./sldsl_cli --serialize examples/demo.sbc --compile-only examples/demo.screen
	./examples/fake_renderer examples/hud.screen > examples/fake_renderer.out.txt

.PHONY: all clean test
