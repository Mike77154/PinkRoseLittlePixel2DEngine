CC=gcc
CFLAGS=-std=c89 -pedantic -Wall -Wextra -O2

SRC=gs_diag.c gs_ast.c gs_symtab.c gs_lexer.c gs_parser.c gs_bind.c gs_build.c gs_emit.c gs_runtime.c gs_transpile.c demo_main.c
OBJ=$(SRC:.c=.o)

all: gravdemo

gravdemo: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

clean:
	rm -f $(OBJ) gravdemo
