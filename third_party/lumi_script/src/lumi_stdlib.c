#include "lumi_stdlib.h"
#include "lumi_builtins.h"

void lumi_stdlib_options_default(lumi_stdlib_options* opt)
{
    if (opt == 0) return;
    opt->button_immediate = 1u;
    opt->log_show = 1u;
}

int lumi_stdlib_install(lumi_runtime* rt, const lumi_stdlib_options* opt)
{
    lumi_stdlib_options local_opt;
    lumi_builtin_options bopt;
    if (rt == 0) return LUMI_ERR_BAD_ARG;
    if (opt == 0) {
        lumi_stdlib_options_default(&local_opt);
    } else {
        local_opt = *opt;
    }
    lumi_builtin_options_default(&bopt);
    bopt.button_immediate = local_opt.button_immediate;
    bopt.log_show = local_opt.log_show;
    bopt.bind_ui_aliases = 1u;
    bopt.bind_vm_primitives = 1u;
    return lumi_builtins_install(rt, &bopt);
}
