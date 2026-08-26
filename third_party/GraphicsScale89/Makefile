CC ?= cc
CFLAGS ?= -std=c89 -pedantic-errors -Wall -Wextra -Werror
all: test_graphicscale89
test_graphicscale89: src/graphicscale89.c tests/test_graphicscale89.c
	$(CC) $(CFLAGS) -Iinclude src/graphicscale89.c tests/test_graphicscale89.c -o $@
clean:
	rm -f test_graphicscale89
