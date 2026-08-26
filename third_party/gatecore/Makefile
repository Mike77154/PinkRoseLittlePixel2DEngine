CC ?= gcc
CFLAGS ?= -std=c89 -pedantic -Wall -Wextra -Werror -Iinclude
AR ?= ar
ARFLAGS ?= rcs

SRC = src/gk_common.c src/gk_error.c src/gk_value.c src/gk_store.c src/gk_gate.c src/gk_host.c src/gk_context.c
OBJ = $(SRC:.c=.o)

all: libgatecore.a demo_gatecore test_gatecore

libgatecore.a: $(OBJ)
	$(AR) $(ARFLAGS) $@ $(OBJ)

demo_gatecore: libgatecore.a demo/demo_gatecore.c
	$(CC) $(CFLAGS) demo/demo_gatecore.c libgatecore.a -o demo_gatecore

test_gatecore: libgatecore.a tests/test_gatecore.c
	$(CC) $(CFLAGS) tests/test_gatecore.c libgatecore.a -o test_gatecore

check: test_gatecore
	./test_gatecore

clean:
	rm -f src/*.o libgatecore.a demo_gatecore test_gatecore

.PHONY: all check clean
