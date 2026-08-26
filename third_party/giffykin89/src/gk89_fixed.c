#include "gk89_fixed.h"

gk89_fix gk89_fix_mul(gk89_fix a, gk89_fix b)
{
    return (a * b) / GK89_ONE;
}

gk89_fix gk89_fix_div(gk89_fix a, gk89_fix b)
{
    if (b == 0) {
        return 0;
    }
    return (a * GK89_ONE) / b;
}

gk89_fix gk89_fix_lerp(gk89_fix a, gk89_fix b, gk89_fix t)
{
    return a + gk89_fix_mul((b - a), t);
}
