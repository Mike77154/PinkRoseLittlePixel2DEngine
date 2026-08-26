CC ?= cc
CFLAGS ?= -std=c89 -Wall -Wextra -Werror -pedantic -Iinclude
AR ?= ar
ARFLAGS ?= rcs

SRC = $(wildcard src/*.c)
OBJ = $(SRC:.c=.o)
LIB = liblumi.a
TESTS = tests/test_lumi_smoke tests/test_lumi_minimum

all: $(LIB) examples/lumi_host

$(LIB): $(OBJ)
	$(AR) $(ARFLAGS) $(LIB) $(OBJ)

examples/lumi_host: $(LIB) examples/host_main.c
	$(CC) $(CFLAGS) examples/host_main.c $(LIB) -o examples/lumi_host

tests/test_lumi_smoke: $(LIB) tests/test_lumi_smoke.c
	$(CC) $(CFLAGS) tests/test_lumi_smoke.c $(LIB) -o tests/test_lumi_smoke

tests/test_lumi_minimum: $(LIB) tests/test_lumi_minimum.c
	$(CC) $(CFLAGS) tests/test_lumi_minimum.c $(LIB) -o tests/test_lumi_minimum

test: $(TESTS)
	./tests/test_lumi_smoke
	./tests/test_lumi_minimum

clean:
	rm -f src/*.o $(LIB) examples/lumi_host $(TESTS)

.PHONY: all test clean
