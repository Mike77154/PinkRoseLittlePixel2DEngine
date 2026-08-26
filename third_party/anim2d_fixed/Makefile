CC ?= cc
CFLAGS ?= -std=c89 -pedantic -Wall -Wextra -Werror -O2
CPPFLAGS ?= -Isrc

LIB_OBJS = src/anim2d_fixed.o
DEMO_OBJS = demo/demo_ppm.o
TEST_OBJS = test/test_anim2d.o

all: demo_ppm test_anim2d

demo_ppm: $(LIB_OBJS) $(DEMO_OBJS)
	$(CC) $(CFLAGS) -o $@ $(LIB_OBJS) $(DEMO_OBJS)

test_anim2d: $(LIB_OBJS) $(TEST_OBJS)
	$(CC) $(CFLAGS) -o $@ $(LIB_OBJS) $(TEST_OBJS)

src/anim2d_fixed.o: src/anim2d_fixed.c src/anim2d_fixed.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ src/anim2d_fixed.c

demo/demo_ppm.o: demo/demo_ppm.c src/anim2d_fixed.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ demo/demo_ppm.c

test/test_anim2d.o: test/test_anim2d.c src/anim2d_fixed.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ test/test_anim2d.c

clean:
	rm -f $(LIB_OBJS) $(DEMO_OBJS) $(TEST_OBJS) demo_ppm test_anim2d demo_*.ppm

.PHONY: all clean
