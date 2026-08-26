#ifndef PBB2D_MEM_H
#define PBB2D_MEM_H

#include "pbb2d_config.h"
#include <stddef.h>

/* Small memory wrappers. Default builds route to libc. Embedders may either:
 *
 * 1) provide PBB2D_MEMZERO/PBB2D_MEMCOPY/PBB2D_MEMSET macros, or
 * 2) compile with -DPBB2D_USE_LIBC_MEM=0 and include src/pbb2d_mem.c.
 */
#if defined(PBB2D_MEMZERO) || defined(PBB2D_MEMCOPY) || defined(PBB2D_MEMSET)

#ifndef PBB2D_MEMZERO
#define PBB2D_MEMZERO(ptr, size_bytes) ((void)0)
#endif
#ifndef PBB2D_MEMCOPY
#define PBB2D_MEMCOPY(dst, src, size_bytes) ((void)0)
#endif
#ifndef PBB2D_MEMSET
#define PBB2D_MEMSET(ptr, value, size_bytes) ((void)0)
#endif

#define pbb2d_memzero(ptr, size_bytes) PBB2D_MEMZERO((ptr), (size_bytes))
#define pbb2d_memcopy(dst, src, size_bytes) PBB2D_MEMCOPY((dst), (src), (size_bytes))
#define pbb2d_memset(ptr, value, size_bytes) PBB2D_MEMSET((ptr), (value), (size_bytes))

#elif PBB2D_USE_LIBC_MEM

#include <string.h>
#define pbb2d_memzero(ptr, size_bytes) ((void)memset((ptr), 0, (size_bytes)))
#define pbb2d_memcopy(dst, src, size_bytes) ((void)memcpy((dst), (src), (size_bytes)))
#define pbb2d_memset(ptr, value, size_bytes) ((void)memset((ptr), (value), (size_bytes)))

#else

void pbb2d_memzero(void *ptr, size_t size_bytes);
void pbb2d_memcopy(void *dst, const void *src, size_t size_bytes);
void pbb2d_memset(void *ptr, int value, size_t size_bytes);

#endif

#endif
