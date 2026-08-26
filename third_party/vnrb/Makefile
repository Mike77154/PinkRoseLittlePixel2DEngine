CC ?= cc
AR ?= ar
CFLAGS ?= -std=c89 -pedantic -Wall -Wextra -Iinclude
ARFLAGS := rcs
BUILD_DIR ?= build

LIB := $(BUILD_DIR)/libvnrb.a
OBJ := $(BUILD_DIR)/vnrb.o
TEST_BIN := $(BUILD_DIR)/test_vnrb
DEMO_BIN := $(BUILD_DIR)/noio_demo

.PHONY: all test demo clean dirs

all: $(LIB)

dirs:
	mkdir -p $(BUILD_DIR)

$(OBJ): src/vnrb.c include/vnrb.h | dirs
	$(CC) $(CFLAGS) -c src/vnrb.c -o $(OBJ)

$(LIB): $(OBJ)
	$(AR) $(ARFLAGS) $(LIB) $(OBJ)

$(TEST_BIN): tests/test_vnrb.c $(LIB) include/vnrb.h | dirs
	$(CC) $(CFLAGS) tests/test_vnrb.c $(LIB) -o $(TEST_BIN)

test: $(TEST_BIN)
	$(TEST_BIN)

$(DEMO_BIN): examples/noio_demo.c $(LIB) include/vnrb.h | dirs
	$(CC) $(CFLAGS) examples/noio_demo.c $(LIB) -o $(DEMO_BIN)

demo: $(DEMO_BIN)
	$(DEMO_BIN)

clean:
	rm -rf $(BUILD_DIR)
