#include "transpiler.h"

int transpiler_emit_c89_comment(const Program *program, const Symtab *symtab, FILE *out)
{
    const ProfileDecl *profile;
    profile = program->profiles;
    while (profile != (const ProfileDecl *)0) {
        fprintf(out, "/* profile %s on %s */\n",
            symtab_get(symtab, profile->name_sym),
            symtab_get(symtab, profile->host_sym));
        profile = profile->next;
    }
    return 1;
}
