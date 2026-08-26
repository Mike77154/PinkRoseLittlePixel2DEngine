#include <string.h>
#include "nakama_camera_dsl/nkd_util.h"

int nkd_util_min_int(int a, int b)
{
    return a < b ? a : b;
}

int nkd_util_max_int(int a, int b)
{
    return a > b ? a : b;
}

int nkd_util_clamp_int(int value, int lo, int hi)
{
    if (value < lo) {
        return lo;
    }
    if (value > hi) {
        return hi;
    }
    return value;
}

int nkd_util_align4(int value)
{
    if (value <= 0) {
        return 0;
    }
    return (value + 3) & ~3;
}

void nkd_util_zero(void *ptr, int byte_count)
{
    if (ptr == 0 || byte_count <= 0) {
        return;
    }
    memset(ptr, 0, (unsigned int) byte_count);
}
