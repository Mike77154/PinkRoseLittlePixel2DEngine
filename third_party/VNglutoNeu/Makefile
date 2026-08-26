CC      = cc
CFLAGS  = -std=c89 -pedantic -Wall -Wextra -I./src
LDFLAGS =

SRC = \
    src/vngn_api.c \
    src/vngn_arena.c \
    src/vngn_ast.c \
    src/vngn_bindings.c \
    src/vngn_catalog.c \
    src/vngn_ir.c \
    src/vngn_lexer.c \
    src/vngn_parser.c \
    src/vngn_runtime.c \
    src/vngn_symtab.c \
    src/vngn_token.c \
    src/vngn_transpiler.c \
    src/vngn_vm.c \
    src/vngn_cli.c

OBJ = $(SRC:.c=.o)

BIN = bin/vngn

all: $(BIN)

bin:
	mkdir -p bin

$(BIN): bin $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(BIN) $(LDFLAGS)

clean:
	rm -f $(OBJ) $(BIN)

.PHONY: all clean
