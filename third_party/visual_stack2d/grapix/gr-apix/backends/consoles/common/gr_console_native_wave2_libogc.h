#ifndef GR_CONSOLE_NATIVE_WAVE2_LIBOGC_H
#define GR_CONSOLE_NATIVE_WAVE2_LIBOGC_H

#include "gr_console_native_wave1_priv.h"

static int gr__wave2_next_pow2(int value)
{
    int pow2 = 1;
    while (pow2 < value) pow2 <<= 1;
    return pow2;
}

#endif /* GR_CONSOLE_NATIVE_WAVE2_LIBOGC_H */
