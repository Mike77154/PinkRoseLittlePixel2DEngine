CC ?= cc
CFLAGS ?= -std=c89 -Wall -Wextra -Wpedantic
INCLUDES = -Isrc

.PHONY: all clean test

all: demo_console demo_pro test_gmenu89

demo_console: examples/demo_console.c src/gmenu89.c src/gmenu89.h
	$(CC) $(CFLAGS) $(INCLUDES) examples/demo_console.c src/gmenu89.c -o demo_console

demo_pro: examples/demo_pro.c src/gmenu89.c src/gmenu89.h
	$(CC) $(CFLAGS) $(INCLUDES) examples/demo_pro.c src/gmenu89.c -o demo_pro

test_gmenu89: tests/test_gmenu89.c src/gmenu89.c src/gmenu89.h
	$(CC) $(CFLAGS) $(INCLUDES) tests/test_gmenu89.c src/gmenu89.c -o test_gmenu89

test: test_gmenu89
	./test_gmenu89

clean:
	rm -f demo_console demo_pro test_gmenu89 *.o
