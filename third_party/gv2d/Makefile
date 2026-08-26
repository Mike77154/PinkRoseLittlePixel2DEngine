CC ?= gcc
AR ?= ar
CFLAGS ?= -std=c89 -Wall -Wextra -Iinclude
LDFLAGS ?=

BUILD_DIR = build
LIB = $(BUILD_DIR)/libgv2d.a

SRC = \
    src/gv2d_fixed.c \
    src/gv2d_cone.c \
    src/gv2d_sensor.c \
    src/gv2d_los.c \
    src/gv2d_memory.c \
    src/gv2d_debug.c

OBJ = $(SRC:src/%.c=$(BUILD_DIR)/%.o)

.PHONY: all clean test example

all: $(LIB) example test

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(LIB): $(OBJ)
	$(AR) rcs $@ $(OBJ)

example: $(LIB)
	$(CC) $(CFLAGS) examples/tilemap_demo.c $(LIB) $(LDFLAGS) -o $(BUILD_DIR)/tilemap_demo

test: $(LIB)
	$(CC) $(CFLAGS) tests/test_gv2d.c $(LIB) $(LDFLAGS) -o $(BUILD_DIR)/test_gv2d
	$(BUILD_DIR)/test_gv2d

clean:
	rm -rf $(BUILD_DIR)
