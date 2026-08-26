CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Iinclude

SRC = src/gfo_common.c src/gfo_lexer.c src/gfo_sym.c src/gfo_ast.c src/gfo_parser.c src/gfo_ir.c src/gfo_bc.c src/gfo_runtime.c src/gfo_transpile.c
DEMO = examples/main.c

all: gfo_demo

gfo_demo: $(SRC) $(DEMO)
	$(CC) $(CFLAGS) $(SRC) $(DEMO) -o $@

clean:
	rm -f gfo_demo
