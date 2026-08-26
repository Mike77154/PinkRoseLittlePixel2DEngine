#include "sldsl_internal.h"

void sldsl_layout_options_default(SlDslLayoutOptions *options)
{
    if (options == 0) return;
    sldsl_zero(options, (int)sizeof(*options));
    options->root_x = 0;
    options->root_y = 0;
    options->root_w = 640;
    options->root_h = 480;
    options->default_w = 100;
    options->default_h = 20;
    options->text_w = 80;
    options->text_h = 20;
    options->button_w = 120;
    options->button_h = 28;
    options->bar_w = 100;
    options->bar_h = 20;
}

void sldsl_layout_init(SlDslLayout *layout)
{
    if (layout == 0) return;
    sldsl_zero(layout, (int)sizeof(*layout));
}

static int parse_int_value(const char *text, int *out_value)
{
    char tmp[SLDSL_TEXT_SIZE];
    int i;
    int sign;
    int value;
    int digits;
    if (out_value != 0) *out_value = 0;
    if (text == 0) return 0;
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, text, sldsl_len(text));
    i = 0;
    sign = 1;
    if (tmp[i] == '-') { sign = -1; ++i; }
    value = 0;
    digits = 0;
    while (tmp[i] != '\0') {
        if (tmp[i] < '0' || tmp[i] > '9') return 0;
        value = value * 10 + (tmp[i] - '0');
        ++digits;
        ++i;
    }
    if (digits <= 0) return 0;
    if (out_value != 0) *out_value = value * sign;
    return 1;
}

static int node_prop_int(const SlDslAst *ast, int node_index, const char *key, int *out_value)
{
    int ci;
    const SlDslClause *cl;
    if (ast == 0 || key == 0 || node_index < 0 || node_index >= ast->node_count) return 0;
    ci = ast->nodes[node_index].first_clause;
    while (ci >= 0) {
        cl = &ast->clauses[ci];
        if (sldsl_eq(cl->key, key) && parse_int_value(cl->value, out_value)) return 1;
        ci = cl->next_clause;
    }
    return 0;
}

static int max_int(int a, int b)
{
    return a > b ? a : b;
}

static int node_is_layout_box(const SlDslNode *n)
{
    if (n == 0) return 0;
    if (n->kind == SLDSL_NODE_SCREEN) return 1;
    if (n->kind == SLDSL_NODE_STMT) return 1;
    if (n->kind == SLDSL_NODE_HAS) return 1;
    return 0;
}

static int node_is_control(const SlDslNode *n)
{
    if (n == 0) return 0;
    if (n->kind == SLDSL_NODE_IF) return 1;
    if (n->kind == SLDSL_NODE_ELIF) return 1;
    if (n->kind == SLDSL_NODE_ELSE) return 1;
    if (n->kind == SLDSL_NODE_SHOWIF) return 1;
    if (n->kind == SLDSL_NODE_FOR) return 1;
    if (n->kind == SLDSL_NODE_USE) return 1;
    if (n->kind == SLDSL_NODE_ON) return 1;
    return 0;
}

static int default_w_for_name(const SlDslLayoutOptions *opt, const char *name, int available)
{
    if (name != 0) {
        if (sldsl_eq(name, "text") || sldsl_eq(name, "label")) return opt->text_w;
        if (sldsl_eq(name, "button") || sldsl_eq(name, "textbutton") || sldsl_eq(name, "imagebutton")) return opt->button_w;
        if (sldsl_eq(name, "bar")) return opt->bar_w;
        if (sldsl_eq(name, "vbar")) return opt->bar_h;
        if (sldsl_eq(name, "null")) return 0;
    }
    if (available > 0) return available;
    return opt->default_w;
}

static int default_h_for_name(const SlDslLayoutOptions *opt, const char *name)
{
    if (name != 0) {
        if (sldsl_eq(name, "text") || sldsl_eq(name, "label")) return opt->text_h;
        if (sldsl_eq(name, "button") || sldsl_eq(name, "textbutton") || sldsl_eq(name, "imagebutton")) return opt->button_h;
        if (sldsl_eq(name, "bar")) return opt->bar_h;
        if (sldsl_eq(name, "vbar")) return opt->bar_w;
        if (sldsl_eq(name, "null")) return 0;
    }
    return opt->default_h;
}

static int layout_add_box(SlDslLayout *layout, int node_index, int parent_index, const char *kind, int x, int y, int w, int h)
{
    int idx;
    if (layout == 0) return SLDSL_ERR_CAPACITY;
    if (layout->box_count >= SLDSL_MAX_LAYOUT_BOXES) return SLDSL_ERR_CAPACITY;
    idx = layout->box_count;
    ++layout->box_count;
    sldsl_zero(&layout->boxes[idx], (int)sizeof(layout->boxes[idx]));
    layout->boxes[idx].node_index = node_index;
    layout->boxes[idx].parent_index = parent_index;
    sldsl_copy(layout->boxes[idx].kind, SLDSL_NAME_SIZE, kind != 0 ? kind : "");
    layout->boxes[idx].x = x;
    layout->boxes[idx].y = y;
    layout->boxes[idx].w = w;
    layout->boxes[idx].h = h;
    return idx;
}

static int layout_visit(const SlDslAst *ast, int node_index, int parent_box, int x, int y, int available_w, int available_h, const SlDslLayoutOptions *opt, SlDslLayout *layout);

static int layout_visit_children(const SlDslAst *ast, int parent_node, int box_index, int x, int y, int available_w, int available_h, const SlDslLayoutOptions *opt, SlDslLayout *layout, const char *layout_name, int padding, int spacing, int *out_right, int *out_bottom)
{
    int ch;
    int child_box;
    int cursor_x;
    int cursor_y;
    int right;
    int bottom;
    int cols;
    int col;
    int row_h;
    int cell_w;
    const SlDslLayoutBox *b;
    cursor_x = x;
    cursor_y = y;
    right = x;
    bottom = y;
    cols = 0;
    col = 0;
    row_h = 0;
    if (sldsl_eq(layout_name, "grid")) {
        if (!node_prop_int(ast, parent_node, "cols", &cols)) cols = 1;
        if (cols <= 0) cols = 1;
    }
    cell_w = cols > 0 ? available_w / cols : available_w;
    ch = ast->nodes[parent_node].first_child;
    while (ch >= 0) {
        child_box = layout_visit(ast, ch, box_index, cursor_x, cursor_y, cols > 0 ? cell_w : available_w, available_h, opt, layout);
        if (child_box >= 0) {
            b = &layout->boxes[child_box];
            right = max_int(right, b->x + b->w);
            bottom = max_int(bottom, b->y + b->h);
            if (sldsl_eq(layout_name, "vbox")) {
                cursor_y = b->y + b->h + spacing;
            } else if (sldsl_eq(layout_name, "hbox")) {
                cursor_x = b->x + b->w + spacing;
            } else if (sldsl_eq(layout_name, "grid")) {
                row_h = max_int(row_h, b->h);
                ++col;
                if (col >= cols) {
                    col = 0;
                    cursor_x = x;
                    cursor_y = cursor_y + row_h + spacing;
                    row_h = 0;
                } else {
                    cursor_x = cursor_x + cell_w + spacing;
                }
            }
        }
        ch = ast->nodes[ch].next_sibling;
    }
    if (out_right != 0) *out_right = right + padding;
    if (out_bottom != 0) *out_bottom = bottom + padding;
    return SLDSL_OK;
}

static int layout_visit(const SlDslAst *ast, int node_index, int parent_box, int x, int y, int available_w, int available_h, const SlDslLayoutOptions *opt, SlDslLayout *layout)
{
    const SlDslNode *n;
    char name[SLDSL_NAME_SIZE];
    int w;
    int h;
    int tmp;
    int padding;
    int spacing;
    int explicit_w;
    int explicit_h;
    int box_index;
    int max_right;
    int max_bottom;
    int child_w;
    int child_h;
    if (ast == 0 || layout == 0 || opt == 0 || node_index < 0 || node_index >= ast->node_count) return -1;
    n = &ast->nodes[node_index];
    if (n->kind == SLDSL_NODE_ROOT || node_is_control(n)) {
        layout_visit_children(ast, node_index, parent_box, x, y, available_w, available_h, opt, layout, "fixed", 0, 0, 0, 0);
        return -1;
    }
    if (!node_is_layout_box(n)) return -1;
    if (n->kind == SLDSL_NODE_HAS) sldsl_copy(name, SLDSL_NAME_SIZE, n->tail);
    else sldsl_copy(name, SLDSL_NAME_SIZE, n->head);
    explicit_w = 0;
    explicit_h = 0;
    w = 0;
    h = 0;
    if (n->kind == SLDSL_NODE_SCREEN) {
        w = opt->root_w;
        h = opt->root_h;
        explicit_w = 1;
        explicit_h = 1;
        x = opt->root_x;
        y = opt->root_y;
    }
    if (node_prop_int(ast, node_index, "width", &tmp) || node_prop_int(ast, node_index, "xsize", &tmp)) {
        w = tmp;
        explicit_w = 1;
    }
    if (node_prop_int(ast, node_index, "height", &tmp) || node_prop_int(ast, node_index, "ysize", &tmp)) {
        h = tmp;
        explicit_h = 1;
    }
    if (!explicit_w) w = default_w_for_name(opt, name, available_w);
    if (!explicit_h) h = default_h_for_name(opt, name);
    if (node_prop_int(ast, node_index, "xpos", &tmp)) x = tmp;
    if (node_prop_int(ast, node_index, "ypos", &tmp)) y = tmp;
    padding = 0;
    spacing = 0;
    if (node_prop_int(ast, node_index, "padding", &tmp)) padding = tmp;
    else if (node_prop_int(ast, node_index, "xpadding", &tmp)) padding = tmp;
    if (node_prop_int(ast, node_index, "spacing", &tmp)) spacing = tmp;
    box_index = layout_add_box(layout, node_index, parent_box, name, x, y, w, h);
    if (box_index < 0) return box_index;
    child_w = w - padding * 2;
    child_h = h - padding * 2;
    if (child_w < 0) child_w = 0;
    if (child_h < 0) child_h = 0;
    max_right = x + padding;
    max_bottom = y + padding;
    layout_visit_children(ast, node_index, box_index, x + padding, y + padding, child_w, child_h, opt, layout, name, padding, spacing, &max_right, &max_bottom);
    if (!explicit_w && ast->nodes[node_index].first_child >= 0) layout->boxes[box_index].w = max_int(w, max_right - x);
    if (!explicit_h && ast->nodes[node_index].first_child >= 0) layout->boxes[box_index].h = max_int(h, max_bottom - y);
    return box_index;
}

int sldsl_layout_resolve(const SlDslAst *ast, int root_node, const SlDslLayoutOptions *options, SlDslLayout *layout)
{
    SlDslLayoutOptions defaults;
    const SlDslLayoutOptions *opt;
    if (ast == 0 || layout == 0) return SLDSL_ERR;
    if (options == 0) {
        sldsl_layout_options_default(&defaults);
        opt = &defaults;
    } else {
        opt = options;
    }
    if (root_node < 0 || root_node >= ast->node_count) root_node = 0;
    sldsl_layout_init(layout);
    layout_visit(ast, root_node, -1, opt->root_x, opt->root_y, opt->root_w, opt->root_h, opt, layout);
    return SLDSL_OK;
}

void sldsl_dump_layout(const SlDslLayout *layout, SlDslEmitFn emit, void *user)
{
    int i;
    const SlDslLayoutBox *b;
    if (layout == 0) return;
    for (i = 0; i < layout->box_count; ++i) {
        b = &layout->boxes[i];
        sldsl_emit(emit, user, "layout.box node=");
        sldsl_emit_int(emit, user, b->node_index);
        sldsl_emit(emit, user, " parent=");
        sldsl_emit_int(emit, user, b->parent_index);
        sldsl_emit(emit, user, " kind=");
        sldsl_emit(emit, user, b->kind);
        sldsl_emit(emit, user, " x=");
        sldsl_emit_int(emit, user, b->x);
        sldsl_emit(emit, user, " y=");
        sldsl_emit_int(emit, user, b->y);
        sldsl_emit(emit, user, " w=");
        sldsl_emit_int(emit, user, b->w);
        sldsl_emit(emit, user, " h=");
        sldsl_emit_int(emit, user, b->h);
        sldsl_emit(emit, user, "\n");
    }
}
