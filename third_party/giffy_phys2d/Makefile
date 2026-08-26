CC ?= gcc
CFLAGS ?= -ansi -pedantic -Wall -Wextra -Iinclude
AR ?= ar

LIB = libgp2d.a
OBJS = src/gp2d.o

all: $(LIB) tests/test_gp2d examples/platformer_no_collision examples/spring_chain

$(LIB): $(OBJS)
	$(AR) rcs $(LIB) $(OBJS)

src/gp2d.o: src/gp2d.c include/gp2d.h
	$(CC) $(CFLAGS) -c src/gp2d.c -o src/gp2d.o

tests/test_gp2d: tests/test_gp2d.c $(LIB)
	$(CC) $(CFLAGS) tests/test_gp2d.c $(LIB) -o tests/test_gp2d

examples/platformer_no_collision: examples/platformer_no_collision.c $(LIB)
	$(CC) $(CFLAGS) examples/platformer_no_collision.c $(LIB) -o examples/platformer_no_collision

examples/spring_chain: examples/spring_chain.c $(LIB)
	$(CC) $(CFLAGS) examples/spring_chain.c $(LIB) -o examples/spring_chain

check: tests/test_gp2d
	./tests/test_gp2d

clean:
	rm -f $(OBJS) $(LIB) tests/test_gp2d examples/platformer_no_collision examples/spring_chain
