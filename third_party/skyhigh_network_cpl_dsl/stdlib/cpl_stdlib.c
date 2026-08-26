#include "cpl_stdlib.h"

const char *cpl_stdlib_usage_name(int index)
{
    switch (index) {
    case 0: return "camera";
    case 1: return "movement";
    case 2: return "input";
    case 3: return "sensor";
    case 4: return "actuator";
    case 5: return "drive";
    }
    return "";
}

int cpl_stdlib_usage_count(void)
{
    return 6;
}
