#ifndef PBB2D_CONFIG_H
#define PBB2D_CONFIG_H

#define PBB2D_VERSION_MAJOR 0
#define PBB2D_VERSION_MINOR 4
#define PBB2D_VERSION_PATCH 0

#ifndef PBB2D_MAX_PROJECTILES
#define PBB2D_MAX_PROJECTILES 512
#endif

#ifndef PBB2D_MAX_DEFS
#define PBB2D_MAX_DEFS 128
#endif

#ifndef PBB2D_MAX_HIT_MEMORY
#define PBB2D_MAX_HIT_MEMORY 8
#endif

#ifndef PBB2D_MAX_OBJECT_STEPS
#define PBB2D_MAX_OBJECT_STEPS 8
#endif

#ifndef PBB2D_MAX_CHILD_SPAWN
#define PBB2D_MAX_CHILD_SPAWN 32
#endif

#ifndef PBB2D_USER_INT_COUNT
#define PBB2D_USER_INT_COUNT 8
#endif

#ifndef PBB2D_USER_FP_COUNT
#define PBB2D_USER_FP_COUNT 8
#endif

#ifndef PBB2D_MAX_WEAPONS
#define PBB2D_MAX_WEAPONS 32
#endif

#ifndef PBB2D_MAX_WEAPON_LEVELS
#define PBB2D_MAX_WEAPON_LEVELS 4
#endif

#ifndef PBB2D_FP_SHIFT
#define PBB2D_FP_SHIFT 8
#endif

#ifndef PBB2D_FP_TYPE
#define PBB2D_FP_TYPE long
#endif

/* Wide type used internally by mul/div before shifting.
 * MSVC gets __int64. GNU/Clang get a long long typedef wrapped in
 * __extension__, so strict C89 + -pedantic -Werror stays clean while still
 * avoiding 32-bit fixed-point multiply overflow on Win32/MinGW builds.
 * You can always override this macro from the build system.
 */
#ifndef PBB2D_FP_WIDE_TYPE
#if defined(_MSC_VER)
#define PBB2D_FP_WIDE_TYPE __int64
#elif defined(__GNUC__) || defined(__clang__)
__extension__ typedef long long pbb2d_default_wide;
#define PBB2D_FP_WIDE_TYPE pbb2d_default_wide
#else
#define PBB2D_FP_WIDE_TYPE long
#endif
#endif

#ifndef PBB2D_USE_ACTIVE_LIST
#define PBB2D_USE_ACTIVE_LIST 1
#endif

/* 0 = swap-remove, faster but unordered. 1 = stable compaction. */
#ifndef PBB2D_ACTIVE_REMOVE_STABLE
#define PBB2D_ACTIVE_REMOVE_STABLE 0
#endif

#ifndef PBB2D_SKIP_NEWBORNS_THIS_FRAME
#define PBB2D_SKIP_NEWBORNS_THIS_FRAME 1
#endif

#ifndef PBB2D_MAX_EVENT_QUEUE
#define PBB2D_MAX_EVENT_QUEUE 64
#endif

#ifndef PBB2D_EVENT_QUEUE_MIN_SEVERITY
#define PBB2D_EVENT_QUEUE_MIN_SEVERITY 1
#endif

#ifndef PBB2D_EVENT_QUEUE_DROP_LOW_SEVERITY
#define PBB2D_EVENT_QUEUE_DROP_LOW_SEVERITY 1
#endif

#ifndef PBB2D_ENABLE_EVENT_QUEUE
#define PBB2D_ENABLE_EVENT_QUEUE 1
#endif

#ifndef PBB2D_EMIT_UPDATE_EVENTS
#define PBB2D_EMIT_UPDATE_EVENTS 0
#endif

#ifndef PBB2D_RNG_DEFAULT_SEED
#define PBB2D_RNG_DEFAULT_SEED 1103515245u
#endif

#ifndef PBB2D_USE_LIBC_MEM
#define PBB2D_USE_LIBC_MEM 1
#endif

#ifndef PBB2D_ENABLE_TYPE_STATS
#define PBB2D_ENABLE_TYPE_STATS 1
#endif

#endif
