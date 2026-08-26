CC ?= cc
CFLAGS ?= -std=c89 -pedantic -Wall -Wextra -Iinclude
CHECK_CFLAGS ?= -std=c89 -pedantic -Wall -Wextra -Werror -Iinclude
SRC = src/pbb2d_fixed.c src/pbb2d_events.c src/pbb2d_collision.c src/pbb2d_core.c src/pbb2d_weapon.c src/pbb2d_emitter.c src/pbb2d_mem.c src/pbb2d_broadphase_adapter.c
DEMO = examples/pbb2d_null_demo.c
PROFILE_DEMO = examples/pbb2d_profile_demo.c
NEWBORN_TEST = tests/pbb2d_newborn_test.c
WEAPON_TEST = tests/pbb2d_weapon_cache_test.c
CORE_V03_TEST = tests/pbb2d_core_v03_test.c
WEAPON_V03_TEST = tests/pbb2d_weapon_v03_test.c
EMITTER_V03_TEST = tests/pbb2d_emitter_v03_test.c
CORE_V04_TEST = tests/pbb2d_core_v04_test.c
STRESS_TEST = tests/pbb2d_stress_test.c

all: demo

demo: $(SRC) $(DEMO)
	$(CC) $(CFLAGS) $(SRC) $(DEMO) -o demo

profile_demo: $(SRC) $(PROFILE_DEMO)
	$(CC) $(CFLAGS) $(SRC) $(PROFILE_DEMO) -o profile_demo

check:
	$(CC) $(CHECK_CFLAGS) $(SRC) $(DEMO) -o demo_check
	./demo_check
	$(CC) $(CHECK_CFLAGS) -DPBB2D_USE_ACTIVE_LIST=0 -DPBB2D_SKIP_NEWBORNS_THIS_FRAME=0 -DPBB2D_FP_TYPE=int $(SRC) $(DEMO) -o demo_check_scan
	./demo_check_scan
	$(CC) $(CHECK_CFLAGS) $(SRC) $(NEWBORN_TEST) -o newborn_check
	./newborn_check
	$(CC) $(CHECK_CFLAGS) -DPBB2D_USE_ACTIVE_LIST=0 $(SRC) $(NEWBORN_TEST) -o newborn_check_scan
	./newborn_check_scan
	$(CC) $(CHECK_CFLAGS) $(SRC) $(WEAPON_TEST) -o weapon_check
	./weapon_check
	$(CC) $(CHECK_CFLAGS) -DPBB2D_USE_ACTIVE_LIST=0 $(SRC) $(WEAPON_TEST) -o weapon_check_scan
	./weapon_check_scan
	$(CC) $(CHECK_CFLAGS) $(SRC) $(CORE_V03_TEST) -o core_v03_check
	./core_v03_check
	$(CC) $(CHECK_CFLAGS) -DPBB2D_USE_ACTIVE_LIST=0 $(SRC) $(CORE_V03_TEST) -o core_v03_check_scan
	./core_v03_check_scan
	$(CC) $(CHECK_CFLAGS) -DPBB2D_ACTIVE_REMOVE_STABLE=1 $(SRC) $(CORE_V03_TEST) -o core_v03_check_stable
	./core_v03_check_stable
	$(CC) $(CHECK_CFLAGS) $(SRC) $(WEAPON_V03_TEST) -o weapon_v03_check
	./weapon_v03_check
	$(CC) $(CHECK_CFLAGS) $(SRC) $(EMITTER_V03_TEST) -o emitter_v03_check
	./emitter_v03_check
	$(CC) $(CHECK_CFLAGS) $(SRC) $(CORE_V04_TEST) -o core_v04_check
	./core_v04_check
	$(CC) $(CHECK_CFLAGS) -DPBB2D_USE_ACTIVE_LIST=0 $(SRC) $(CORE_V04_TEST) -o core_v04_check_scan
	./core_v04_check_scan
	$(CC) $(CHECK_CFLAGS) -DPBB2D_ACTIVE_REMOVE_STABLE=1 $(SRC) $(CORE_V04_TEST) -o core_v04_check_stable
	./core_v04_check_stable
	$(CC) $(CHECK_CFLAGS) -DPBB2D_MAX_PROJECTILES=1024 $(SRC) $(STRESS_TEST) -o stress_check
	./stress_check
	$(CC) $(CHECK_CFLAGS) -DPBB2D_MAX_PROJECTILES=4096 $(SRC) $(STRESS_TEST) -o stress_4096_check
	./stress_4096_check

check_sanitized:
	$(CC) $(CHECK_CFLAGS) -fsanitize=address,undefined $(SRC) $(DEMO) -o asan_pbb2d_null_demo
	./asan_pbb2d_null_demo
	$(CC) $(CHECK_CFLAGS) -fsanitize=address,undefined $(SRC) $(NEWBORN_TEST) -o asan_pbb2d_newborn_test
	./asan_pbb2d_newborn_test
	$(CC) $(CHECK_CFLAGS) -fsanitize=address,undefined $(SRC) $(WEAPON_TEST) -o asan_pbb2d_weapon_cache_test
	./asan_pbb2d_weapon_cache_test
	$(CC) $(CHECK_CFLAGS) -fsanitize=address,undefined $(SRC) $(CORE_V03_TEST) -o asan_pbb2d_core_v03_test
	./asan_pbb2d_core_v03_test
	$(CC) $(CHECK_CFLAGS) -fsanitize=address,undefined $(SRC) $(WEAPON_V03_TEST) -o asan_pbb2d_weapon_v03_test
	./asan_pbb2d_weapon_v03_test
	$(CC) $(CHECK_CFLAGS) -fsanitize=address,undefined $(SRC) $(EMITTER_V03_TEST) -o asan_pbb2d_emitter_v03_test
	./asan_pbb2d_emitter_v03_test
	$(CC) $(CHECK_CFLAGS) -fsanitize=address,undefined $(SRC) $(CORE_V04_TEST) -o asan_pbb2d_core_v04_test
	./asan_pbb2d_core_v04_test
	$(CC) $(CHECK_CFLAGS) -fsanitize=address,undefined -DPBB2D_MAX_PROJECTILES=1024 $(SRC) $(STRESS_TEST) -o asan_pbb2d_stress_test
	./asan_pbb2d_stress_test

clean:
	rm -f demo profile_demo demo_check demo_check_scan newborn_check newborn_check_scan weapon_check weapon_check_scan core_v03_check core_v03_check_scan core_v03_check_stable weapon_v03_check emitter_v03_check core_v04_check core_v04_check_scan core_v04_check_stable stress_check stress_4096_check asan_pbb2d_null_demo asan_pbb2d_newborn_test asan_pbb2d_weapon_cache_test asan_pbb2d_core_v03_test asan_pbb2d_weapon_v03_test asan_pbb2d_emitter_v03_test asan_pbb2d_core_v04_test asan_pbb2d_stress_test
