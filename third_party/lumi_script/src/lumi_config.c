#include "lumi_config.h"

const char* lumi_config_build_name(void)
{
    return LUMI_BUILD_NAME;
}

const char* lumi_config_build_version(void)
{
    return LUMI_BUILD_VERSION;
}

lumi_u32 lumi_config_fixed_shift(void)
{
    return (lumi_u32)LUMI_FIXED_SHIFT;
}

lumi_i32 lumi_config_fixed_one(void)
{
    return (lumi_i32)LUMI_FIXED_ONE;
}
