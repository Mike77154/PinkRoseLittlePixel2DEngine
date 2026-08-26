CC ?= cc
CFLAGS ?= -std=c89 -Wall -Wextra -Werror -pedantic -Iinclude
LDFLAGS ?=

BUILD_DIR = build
PREVIEW_DIR = preview

LIB_SRC = src/gbar89.c

.PHONY: all run test clean dirs

all: dirs \
	$(BUILD_DIR)/gbar89_health_render_demo \
	$(BUILD_DIR)/gbar89_agnostic_showcase \
	$(BUILD_DIR)/gbar89_industrial_features \
	$(BUILD_DIR)/gbar89_selftest

dirs:
	mkdir -p $(BUILD_DIR) $(PREVIEW_DIR)

$(BUILD_DIR)/gbar89_health_render_demo: $(LIB_SRC) examples/gbar89_health_render_demo.c include/gbar89.h | dirs
	$(CC) $(CFLAGS) $(LIB_SRC) examples/gbar89_health_render_demo.c -o $@ $(LDFLAGS)

$(BUILD_DIR)/gbar89_agnostic_showcase: $(LIB_SRC) examples/gbar89_agnostic_showcase.c include/gbar89.h | dirs
	$(CC) $(CFLAGS) $(LIB_SRC) examples/gbar89_agnostic_showcase.c -o $@ $(LDFLAGS)

$(BUILD_DIR)/gbar89_industrial_features: $(LIB_SRC) examples/gbar89_industrial_features.c include/gbar89.h | dirs
	$(CC) $(CFLAGS) $(LIB_SRC) examples/gbar89_industrial_features.c -o $@ $(LDFLAGS)

$(BUILD_DIR)/gbar89_selftest: $(LIB_SRC) tests/gbar89_selftest.c include/gbar89.h | dirs
	$(CC) $(CFLAGS) $(LIB_SRC) tests/gbar89_selftest.c -o $@ $(LDFLAGS)

run: all
	./$(BUILD_DIR)/gbar89_health_render_demo
	mv -f gbar89_health_render.ppm $(PREVIEW_DIR)/gbar89_health_render.ppm
	./$(BUILD_DIR)/gbar89_agnostic_showcase
	./$(BUILD_DIR)/gbar89_industrial_features

test: all
	./$(BUILD_DIR)/gbar89_selftest

clean:
	rm -rf $(BUILD_DIR)
	rm -f $(PREVIEW_DIR)/*.ppm
	rm -f gbar89_health_render.ppm
