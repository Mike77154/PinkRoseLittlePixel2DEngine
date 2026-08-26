CC=cc
AR=ar
CFLAGS=-std=c89 -Wall -Wextra -pedantic
OUT_DIR=out
CLI_OUT=$(OUT_DIR)/nakama_camera_dsl_cli
LIB_OUT=$(OUT_DIR)/libnakama_camera_dsl.a
COMPILER_DEMO=$(OUT_DIR)/nkd_compiler_demo

MODULES=token symtab polysym config lexer parser ast bytecode VM runtime CLI IR Transpiler arena alloc program warper types registry common build API stdlib compiler span util io error stream value store semantics opcodes built-ins
INCLUDES=$(foreach d,$(MODULES),-I$(d)/include)
ALL_SRCS=$(foreach d,$(MODULES),$(wildcard $(d)/src/*.c))
NO_CLI_SRCS=$(filter-out CLI/src/%.c,$(ALL_SRCS))
LIB_SRCS=$(NO_CLI_SRCS)

all: cli

$(OUT_DIR):
	mkdir -p $(OUT_DIR)

cli: $(OUT_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) $(ALL_SRCS) -o $(CLI_OUT)

lib: $(OUT_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $(LIB_SRCS)
	$(AR) rcs $(LIB_OUT) *.o
	rm -f *.o

run: cli
	./$(CLI_OUT) examples/camera_demo.nkd --run

compiler-demo: $(OUT_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) $(NO_CLI_SRCS) examples/compiler_module_demo.c -o $(COMPILER_DEMO)
	./$(COMPILER_DEMO)

audit:
	@echo "checking project source for heap allocation calls and floating-point types..."
	@! grep -RInE '\\b(malloc|calloc|realloc|free|sbrk|mmap|munmap|HeapAlloc|GlobalAlloc|LocalAlloc)\\b|\\b(float|double)\\b' \
		--include='*.c' --include='*.h' .
	@echo "audit ok"

clean:
	rm -rf $(OUT_DIR) *.o
