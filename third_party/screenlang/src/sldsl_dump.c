#include "sldsl_internal.h"

static void emit_json_string(SlDslEmitFn emit, void *user, const char *s)
{
    int i;
    char buf[8];
    sldsl_emit(emit, user, "\"");
    if (s != 0) {
        for (i = 0; s[i] != '\0'; ++i) {
            if (s[i] == '\\') sldsl_emit(emit, user, "\\\\");
            else if (s[i] == '"') sldsl_emit(emit, user, "\\\"");
            else if (s[i] == '\n') sldsl_emit(emit, user, "\\n");
            else if (s[i] == '\r') sldsl_emit(emit, user, "\\r");
            else if (s[i] == '\t') sldsl_emit(emit, user, "\\t");
            else {
                buf[0] = s[i];
                buf[1] = '\0';
                sldsl_emit(emit, user, buf);
            }
        }
    }
    sldsl_emit(emit, user, "\"");
}

void sldsl_dump_ast(const SlDslRegistry *registry, const SlDslAst *ast, SlDslEmitFn emit, void *user)
{
    int i;
    int k;
    int ci;
    const SlDslNode *n;
    const SlDslClause *cl;
    (void)registry;
    if (ast == 0) return;
    for (i = 0; i < ast->node_count; ++i) {
        n = &ast->nodes[i];
        sldsl_emit_indent(emit, user, n->depth);
        sldsl_emit(emit, user, "[");
        sldsl_emit_int_pad3(emit, user, i);
        sldsl_emit(emit, user, "] ");
        sldsl_emit(emit, user, sldsl_node_kind_name(n->kind));
        sldsl_emit(emit, user, " id=");
        sldsl_emit_int(emit, user, n->stable_id);
        sldsl_emit(emit, user, " head='");
        sldsl_emit(emit, user, n->head);
        sldsl_emit(emit, user, "' tail='");
        sldsl_emit(emit, user, n->tail);
        sldsl_emit(emit, user, "' line=");
        sldsl_emit_int(emit, user, n->line);
        sldsl_emit(emit, user, " parent=");
        sldsl_emit_int(emit, user, n->parent);
        sldsl_emit_lf(emit, user);
        ci = n->first_clause;
        while (ci >= 0) {
            cl = &ast->clauses[ci];
            for (k = 0; k < n->depth + 1; ++k) sldsl_emit(emit, user, "  ");
            sldsl_emit(emit, user, "- ");
            sldsl_emit(emit, user, cl->key);
            sldsl_emit(emit, user, " = ");
            sldsl_emit(emit, user, cl->value);
            sldsl_emit_lf(emit, user);
            ci = cl->next_clause;
        }
    }
}

void sldsl_dump_ast_jsonlike(const SlDslAst *ast, SlDslEmitFn emit, void *user)
{
    int i;
    int ci;
    int first_clause;
    const SlDslNode *n;
    const SlDslClause *cl;
    if (ast == 0) return;
    sldsl_emit(emit, user, "{\n  \"nodes\": [\n");
    for (i = 0; i < ast->node_count; ++i) {
        n = &ast->nodes[i];
        sldsl_emit(emit, user, "    {\"index\": ");
        sldsl_emit_int(emit, user, i);
        sldsl_emit(emit, user, ", \"id\": ");
        sldsl_emit_int(emit, user, n->stable_id);
        sldsl_emit(emit, user, ", \"kind\": ");
        emit_json_string(emit, user, sldsl_node_kind_name(n->kind));
        sldsl_emit(emit, user, ", \"parent\": ");
        sldsl_emit_int(emit, user, n->parent);
        sldsl_emit(emit, user, ", \"depth\": ");
        sldsl_emit_int(emit, user, n->depth);
        sldsl_emit(emit, user, ", \"line\": ");
        sldsl_emit_int(emit, user, n->line);
        sldsl_emit(emit, user, ", \"head\": ");
        emit_json_string(emit, user, n->head);
        sldsl_emit(emit, user, ", \"tail\": ");
        emit_json_string(emit, user, n->tail);
        sldsl_emit(emit, user, ", \"has_block\": ");
        sldsl_emit_int(emit, user, n->has_block);
        sldsl_emit(emit, user, ", \"clauses\": [");
        first_clause = 1;
        ci = n->first_clause;
        while (ci >= 0) {
            cl = &ast->clauses[ci];
            if (!first_clause) sldsl_emit(emit, user, ", ");
            sldsl_emit(emit, user, "{\"key\": ");
            emit_json_string(emit, user, cl->key);
            sldsl_emit(emit, user, ", \"value\": ");
            emit_json_string(emit, user, cl->value);
            sldsl_emit(emit, user, "}");
            first_clause = 0;
            ci = cl->next_clause;
        }
        sldsl_emit(emit, user, "]}");
        if (i + 1 < ast->node_count) sldsl_emit(emit, user, ",");
        sldsl_emit_lf(emit, user);
    }
    sldsl_emit(emit, user, "  ]\n}\n");
}

void sldsl_dump_registry(const SlDslRegistry *registry, SlDslEmitFn emit, void *user)
{
    int i;
    if (registry == 0) return;
    sldsl_emit(emit, user, "rules=");
    sldsl_emit_int(emit, user, registry->rule_count);
    sldsl_emit(emit, user, " specs=");
    sldsl_emit_int(emit, user, registry->spec_count);
    sldsl_emit_lf(emit, user);
    for (i = 0; i < registry->spec_count; ++i) {
        sldsl_emit(emit, user, "spec ");
        sldsl_emit(emit, user, registry->specs[i].name);
        sldsl_emit(emit, user, " displayable=");
        sldsl_emit_int(emit, user, registry->specs[i].is_displayable);
        sldsl_emit(emit, user, " children=");
        sldsl_emit_int(emit, user, registry->specs[i].children_mode);
        sldsl_emit(emit, user, " pos=");
        sldsl_emit_int(emit, user, registry->specs[i].positional_count);
        sldsl_emit(emit, user, " props=");
        sldsl_emit_int(emit, user, registry->specs[i].property_count);
        sldsl_emit_lf(emit, user);
    }
}
