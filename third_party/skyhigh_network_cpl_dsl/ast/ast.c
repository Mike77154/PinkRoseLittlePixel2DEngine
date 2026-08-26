#include "ast.h"

static void ast_dump_assigns(const Assign *assign, const Symtab *symtab, FILE *out, int indent)
{
    int i;
    while (assign != (const Assign *)0) {
        for (i = 0; i < indent; ++i) {
            fputc(' ', out);
        }
        fprintf(out, "%s=%s\n",
            symtab_get(symtab, assign->key_sym),
            symtab_get(symtab, assign->value_sym));
        assign = assign->next;
    }
}

void ast_dump(const Program *program, const Symtab *symtab, FILE *out)
{
    const ProfileDecl *profile;

    profile = program->profiles;
    while (profile != (const ProfileDecl *)0) {
        const ModuleDecl *module;
        const StateDecl *state;
        const RuleDecl *rule;

        fprintf(out, "profile (%s) on (%s)\n",
            symtab_get(symtab, profile->name_sym),
            symtab_get(symtab, profile->host_sym));
        fprintf(out, "  target: (%s)\n", symtab_get(symtab, profile->target_sym));

        module = profile->modules;
        while (module != (const ModuleDecl *)0) {
            fprintf(out, "  %s: (%s)\n",
                symtab_get(symtab, module->name_sym),
                symtab_get(symtab, module->preset_sym));
            ast_dump_assigns(module->fields, symtab, out, 4);
            module = module->next;
        }

        state = profile->states;
        while (state != (const StateDecl *)0) {
            const StatePatch *patch;
            fprintf(out, "  state (%s)\n", symtab_get(symtab, state->name_sym));
            patch = state->patches;
            while (patch != (const StatePatch *)0) {
                fprintf(out, "    %s:\n", symtab_get(symtab, patch->module_sym));
                ast_dump_assigns(patch->fields, symtab, out, 6);
                patch = patch->next;
            }
            state = state->next;
        }

        rule = profile->rules;
        while (rule != (const RuleDecl *)0) {
            fprintf(out, "  on (%s) => (%s)\n",
                symtab_get(symtab, rule->cond_sym),
                symtab_get(symtab, rule->action_sym));
            rule = rule->next;
        }

        profile = profile->next;
    }
}
