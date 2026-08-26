CC ?= cc
CFLAGS ?= -std=c89 -pedantic -Wall -Wextra -Iinclude
AR ?= ar
ARFLAGS = rcs

LIB = libgscreen89.a
OBJ = build/gscreen89.o

all: $(LIB) demo test

build:
	mkdir -p build

$(OBJ): src/gscreen89.c include/gscreen89.h | build
	$(CC) $(CFLAGS) -c src/gscreen89.c -o $(OBJ)

$(LIB): $(OBJ)
	$(AR) $(ARFLAGS) $(LIB) $(OBJ)

demo: $(LIB) examples/demo_console.c
	$(CC) $(CFLAGS) examples/demo_console.c $(LIB) -o build/demo_console

test: $(LIB) tests/test_api.c
	$(CC) $(CFLAGS) tests/test_api.c $(LIB) -o build/test_api
	./build/test_api

clean:
	rm -rf build $(LIB)
