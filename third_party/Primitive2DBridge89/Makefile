CC ?= cc
CFLAGS ?= -std=c89 -pedantic-errors -Wall -Wextra -Werror
P2D_ROOT ?= ../primitive2d_database89
P2D_SOURCES := $(shell awk '/^SOURCES =/{f=1;next} f{gsub(/\\/,""); if ($$0 ~ /^[[:space:]]*$$/) exit; print "$(P2D_ROOT)/" $$0}' $(P2D_ROOT)/Makefile)
all: test
test:
	$(CC) $(CFLAGS) -Iinclude -I$(P2D_ROOT)/include -I$(P2D_ROOT)/src/core $(P2D_SOURCES) src/primitive2d_bridge89.c tests/test_primitive2d_bridge89.c -o test_primitive2d_bridge89
	./test_primitive2d_bridge89
clean:
	rm -f test_primitive2d_bridge89
