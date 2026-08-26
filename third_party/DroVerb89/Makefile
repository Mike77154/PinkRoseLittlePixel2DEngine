CC ?= cc
CFLAGS ?= -std=c89 -pedantic-errors -Wall -Wextra -Werror
all: test
test:
	$(CC) $(CFLAGS) -Iinclude src/droverb89.c tests/test_droverb89.c -o test_droverb89
	./test_droverb89
clean:
	rm -f test_droverb89
