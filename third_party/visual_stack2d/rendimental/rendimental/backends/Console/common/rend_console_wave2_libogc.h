#ifndef REND_CONSOLE_WAVE2_LIBOGC_H
#define REND_CONSOLE_WAVE2_LIBOGC_H

#include "rend_console_wave1_pixels.h"

static int ren__wave2_next_pow2(int value)
{
    int pow2 = 1;
    while (pow2 < value) pow2 <<= 1;
    return pow2;
}

#endif /* REND_CONSOLE_WAVE2_LIBOGC_H */
