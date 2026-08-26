#include "sldsl_internal.h"

void sldsl_registry_init(SlDslRegistry *registry)
{
    if (registry == 0) return;
    sldsl_zero(registry, (int)sizeof(*registry));
}

int sldsl_find_rule(const SlDslRegistry *registry, int kind, const char *name)
{
    int i;
    if (registry == 0 || name == 0) return -1;
    for (i = 0; i < registry->rule_count; ++i) {
        if (registry->rules[i].kind == kind && sldsl_eq(registry->rules[i].name, name)) return i;
    }
    return -1;
}

static int registry_rule(SlDslRegistry *registry, int kind, const char *name, int singleton, int builtin, int defined_file_index)
{
    int i;
    int idx;
    if (registry == 0 || name == 0 || name[0] == '\0') return SLDSL_ERR;
    for (i = 0; i < registry->rule_count; ++i) {
        if (registry->rules[i].kind == kind && sldsl_eq(registry->rules[i].name, name)) {
            registry->rules[i].singleton = singleton;
            if (!builtin) {
                registry->rules[i].builtin = 0;
                registry->rules[i].defined_file_index = defined_file_index;
            }
            return i;
        }
    }
    if (registry->rule_count >= SLDSL_MAX_RULES) return SLDSL_ERR_CAPACITY;
    idx = registry->rule_count;
    ++registry->rule_count;
    sldsl_zero(&registry->rules[idx], (int)sizeof(registry->rules[idx]));
    sldsl_copy(registry->rules[idx].name, SLDSL_NAME_SIZE, name);
    registry->rules[idx].kind = kind;
    registry->rules[idx].singleton = singleton;
    registry->rules[idx].builtin = builtin;
    registry->rules[idx].defined_file_index = defined_file_index;
    return idx;
}

int sldsl_register_screen_header_prop(SlDslRegistry *registry, const char *name, int singleton, int builtin, int defined_file_index)
{
    return registry_rule(registry, SLDSL_RULE_SCREEN_HEADER_PROP, name, singleton, builtin, defined_file_index);
}

int sldsl_register_style_header_prop(SlDslRegistry *registry, const char *name, int singleton, int builtin, int defined_file_index)
{
    return registry_rule(registry, SLDSL_RULE_STYLE_HEADER_PROP, name, singleton, builtin, defined_file_index);
}

int sldsl_register_runtime_clause(SlDslRegistry *registry, const char *name, int singleton, int builtin, int defined_file_index)
{
    return registry_rule(registry, SLDSL_RULE_RUNTIME_CLAUSE, name, singleton, builtin, defined_file_index);
}

static SlDslStmtSpec *find_spec_mut(SlDslRegistry *registry, const char *name)
{
    int i;
    if (registry == 0 || name == 0) return 0;
    for (i = 0; i < registry->spec_count; ++i) {
        if (sldsl_eq(registry->specs[i].name, name)) return &registry->specs[i];
    }
    return 0;
}

const SlDslStmtSpec *sldsl_find_spec(const SlDslRegistry *registry, const char *name)
{
    int i;
    if (registry == 0 || name == 0) return 0;
    for (i = 0; i < registry->spec_count; ++i) {
        if (sldsl_eq(registry->specs[i].name, name)) return &registry->specs[i];
    }
    return 0;
}

SlDslStmtSpec *sldsl_ensure_spec(SlDslRegistry *registry, const char *name, int builtin, int defined_file_index)
{
    SlDslStmtSpec *spec;
    int idx;
    if (registry == 0 || name == 0 || name[0] == '\0') return 0;
    spec = find_spec_mut(registry, name);
    if (spec != 0) {
        if (!builtin) {
            spec->builtin = 0;
            spec->defined_file_index = defined_file_index;
        }
        return spec;
    }
    if (registry->spec_count >= SLDSL_MAX_SPECS) return 0;
    idx = registry->spec_count;
    ++registry->spec_count;
    sldsl_zero(&registry->specs[idx], (int)sizeof(registry->specs[idx]));
    sldsl_copy(registry->specs[idx].name, SLDSL_NAME_SIZE, name);
    registry->specs[idx].builtin = builtin;
    registry->specs[idx].defined_file_index = defined_file_index;
    registry->specs[idx].children_mode = SLDSL_CHILDREN_UNKNOWN;
    return &registry->specs[idx];
}

int sldsl_register_statement(SlDslRegistry *registry, const char *name, int children_mode, int builtin, int defined_file_index)
{
    SlDslStmtSpec *spec;
    int r;
    r = registry_rule(registry, SLDSL_RULE_STMT, name, 0, builtin, defined_file_index);
    spec = sldsl_ensure_spec(registry, name, builtin, defined_file_index);
    if (spec != 0) spec->children_mode = children_mode;
    return r;
}

int sldsl_register_displayable(SlDslRegistry *registry, const char *name, int children_mode, int builtin, int defined_file_index)
{
    SlDslStmtSpec *spec;
    int r;
    r = sldsl_register_statement(registry, name, children_mode, builtin, defined_file_index);
    spec = sldsl_ensure_spec(registry, name, builtin, defined_file_index);
    if (spec != 0) spec->is_displayable = 1;
    return r;
}

static int spec_add_named(char names[][SLDSL_NAME_SIZE], int *count, int limit, const char *name)
{
    int i;
    if (name == 0 || name[0] == '\0' || count == 0) return SLDSL_ERR;
    for (i = 0; i < *count; ++i) {
        if (sldsl_eq(names[i], name)) return i;
    }
    if (*count >= limit) return SLDSL_ERR_CAPACITY;
    i = *count;
    ++(*count);
    sldsl_copy(names[i], SLDSL_NAME_SIZE, name);
    return i;
}

int sldsl_spec_add_positional(SlDslRegistry *registry, const char *stmt_name, const char *name)
{
    SlDslStmtSpec *spec;
    spec = sldsl_ensure_spec(registry, stmt_name, 1, -1);
    if (spec == 0) return SLDSL_ERR;
    return spec_add_named(spec->positional, &spec->positional_count, SLDSL_MAX_POSITIONALS, name);
}

int sldsl_spec_add_property(SlDslRegistry *registry, const char *stmt_name, const char *name)
{
    SlDslStmtSpec *spec;
    spec = sldsl_ensure_spec(registry, stmt_name, 1, -1);
    if (spec == 0) return SLDSL_ERR;
    return spec_add_named(spec->properties, &spec->property_count, SLDSL_MAX_PROPERTIES, name);
}

int sldsl_spec_has_property(const SlDslStmtSpec *spec, const char *name)
{
    int i;
    if (spec == 0 || name == 0) return 0;
    for (i = 0; i < spec->property_count; ++i) {
        if (sldsl_eq(spec->properties[i], name)) return 1;
    }
    return 0;
}

int sldsl_spec_copy_properties(SlDslRegistry *registry, const char *stmt_name, const char *other_stmt_name)
{
    const SlDslStmtSpec *other;
    int i;
    other = sldsl_find_spec(registry, other_stmt_name);
    if (other == 0) return SLDSL_ERR;
    for (i = 0; i < other->property_count; ++i) sldsl_spec_add_property(registry, stmt_name, other->properties[i]);
    return SLDSL_OK;
}

static const char *group_position[] = { "pos", "xpos", "ypos", "xalign", "yalign", "xanchor", "yanchor", "xoffset", "yoffset", "xcenter", "ycenter", "align", "anchor", "area", "xsize", "ysize", "xminimum", "yminimum", "xmaximum", "ymaximum", "width", "height", "xfill", "yfill", "xfit", "yfit", 0 };
static const char *group_ui[] = { "id", "style", "style_prefix", "style_suffix", "at", "as", "sensitive", "tooltip", "focus", "focus_mask", "modal", "key_events", "extra_alt", "group_alt", "prefer_screen_to_id", "arguments", "properties", 0 };
static const char *group_text[] = { "color", "size", "font", "bold", "italic", "underline", "strikethrough", "text_align", "line_spacing", "outlines", "slow_cps", "kerning", "layout", "substitute", "min_width", 0 };
static const char *group_box[] = { "spacing", "first_spacing", "box_wrap", "box_wrap_spacing", "box_reverse", "box_layout", 0 };
static const char *group_button[] = { "action", "hovered", "unhovered", "selected", "alternate", "clicked", "keysym", "alternate_keysym", "activate_sound", "hover_sound", 0 };
static const char *group_bar[] = { "value", "range", "adjustment", "changed", "step", "bar_invert", "left_bar", "right_bar", "thumb", "hovered", "unhovered", "released", 0 };
static const char *group_window[] = { "background", "foreground", "padding", "xpadding", "ypadding", "left_padding", "right_padding", "top_padding", "bottom_padding", "margin", "xmargin", "ymargin", "left_margin", "right_margin", "top_margin", "bottom_margin", 0 };

int sldsl_spec_add_property_group(SlDslRegistry *registry, const char *stmt_name, const char *group, const char *prefix)
{
    const char **list;
    int i;
    char buf[SLDSL_NAME_SIZE];
    list = 0;
    if (sldsl_eq(group, "position")) list = group_position;
    else if (sldsl_eq(group, "ui")) list = group_ui;
    else if (sldsl_eq(group, "text")) list = group_text;
    else if (sldsl_eq(group, "box")) list = group_box;
    else if (sldsl_eq(group, "button")) list = group_button;
    else if (sldsl_eq(group, "bar")) list = group_bar;
    else if (sldsl_eq(group, "window")) list = group_window;
    if (list == 0) return SLDSL_ERR;
    for (i = 0; list[i] != 0; ++i) {
        if (prefix != 0 && prefix[0] != '\0') {
            sldsl_join2(buf, SLDSL_NAME_SIZE, prefix, list[i]);
            sldsl_spec_add_property(registry, stmt_name, buf);
        } else {
            sldsl_spec_add_property(registry, stmt_name, list[i]);
        }
    }
    return SLDSL_OK;
}

static void add_common_props(SlDslRegistry *r, const char *name)
{
    sldsl_spec_add_property_group(r, name, "position", "");
    sldsl_spec_add_property_group(r, name, "ui", "");
}

static void add_container_props(SlDslRegistry *r, const char *name)
{
    add_common_props(r, name);
    sldsl_spec_add_property_group(r, name, "box", "");
}

static void add_buttonish_props(SlDslRegistry *r, const char *name)
{
    add_common_props(r, name);
    sldsl_spec_add_property_group(r, name, "button", "");
}

void sldsl_registry_init_builtins(SlDslRegistry *r)
{
    if (r == 0) return;
    sldsl_registry_init(r);

    sldsl_register_screen_header_prop(r, "tag", 1, 1, -1);
    sldsl_register_screen_header_prop(r, "zorder", 1, 1, -1);
    sldsl_register_screen_header_prop(r, "modal", 1, 1, -1);
    sldsl_register_screen_header_prop(r, "sensitive", 1, 1, -1);
    sldsl_register_screen_header_prop(r, "variant", 1, 1, -1);
    sldsl_register_screen_header_prop(r, "style_prefix", 1, 1, -1);
    sldsl_register_screen_header_prop(r, "layer", 1, 1, -1);
    sldsl_register_screen_header_prop(r, "roll_forward", 1, 1, -1);

    sldsl_register_style_header_prop(r, "is", 1, 1, -1);
    sldsl_register_style_header_prop(r, "clear", 1, 1, -1);
    sldsl_register_style_header_prop(r, "take", 1, 1, -1);
    sldsl_register_style_header_prop(r, "del", 0, 1, -1);

    sldsl_register_runtime_clause(r, "as", 1, 1, -1);
    sldsl_register_runtime_clause(r, "onlayer", 1, 1, -1);
    sldsl_register_runtime_clause(r, "zorder", 1, 1, -1);
    sldsl_register_runtime_clause(r, "expression", 1, 1, -1);
    sldsl_register_runtime_clause(r, "with", 1, 1, -1);
    sldsl_register_runtime_clause(r, "nopredict", 1, 1, -1);

    sldsl_register_statement(r, "if", SLDSL_CHILDREN_MANY, 1, -1);
    sldsl_register_statement(r, "elif", SLDSL_CHILDREN_MANY, 1, -1);
    sldsl_register_statement(r, "else", SLDSL_CHILDREN_MANY, 1, -1);
    sldsl_register_statement(r, "showif", SLDSL_CHILDREN_MANY, 1, -1);
    sldsl_register_statement(r, "for", SLDSL_CHILDREN_MANY, 1, -1);
    sldsl_register_statement(r, "on", SLDSL_CHILDREN_MANY, 1, -1);
    sldsl_register_statement(r, "use", SLDSL_CHILDREN_MANY, 1, -1);
    sldsl_register_statement(r, "transclude", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_register_statement(r, "default", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_register_statement(r, "has", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_register_statement(r, "properties", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_register_statement(r, "python", SLDSL_CHILDREN_MANY, 1, -1);

    sldsl_register_displayable(r, "text", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_spec_add_positional(r, "text", "text");
    sldsl_spec_add_property_group(r, "text", "text", "");
    add_common_props(r, "text");

    sldsl_register_displayable(r, "add", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_spec_add_positional(r, "add", "displayable");
    add_common_props(r, "add");

    sldsl_register_displayable(r, "null", SLDSL_CHILDREN_NONE, 1, -1);
    add_common_props(r, "null");
    sldsl_spec_add_property(r, "null", "width");
    sldsl_spec_add_property(r, "null", "height");

    sldsl_register_displayable(r, "label", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_spec_add_positional(r, "label", "text");
    sldsl_spec_add_property_group(r, "label", "text", "");
    sldsl_spec_add_property_group(r, "label", "window", "");
    add_common_props(r, "label");

    sldsl_register_displayable(r, "frame", SLDSL_CHILDREN_MANY, 1, -1);
    add_common_props(r, "frame");
    sldsl_spec_add_property_group(r, "frame", "window", "");

    sldsl_register_displayable(r, "window", SLDSL_CHILDREN_MANY, 1, -1);
    add_common_props(r, "window");
    sldsl_spec_add_property_group(r, "window", "window", "");

    sldsl_register_displayable(r, "button", SLDSL_CHILDREN_MANY, 1, -1);
    add_buttonish_props(r, "button");

    sldsl_register_displayable(r, "textbutton", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_spec_add_positional(r, "textbutton", "text");
    sldsl_spec_add_property_group(r, "textbutton", "text", "");
    add_buttonish_props(r, "textbutton");

    sldsl_register_displayable(r, "hbox", SLDSL_CHILDREN_MANY, 1, -1);
    add_container_props(r, "hbox");

    sldsl_register_displayable(r, "vbox", SLDSL_CHILDREN_MANY, 1, -1);
    add_container_props(r, "vbox");

    sldsl_register_displayable(r, "fixed", SLDSL_CHILDREN_MANY, 1, -1);
    add_common_props(r, "fixed");

    sldsl_register_displayable(r, "grid", SLDSL_CHILDREN_MANY, 1, -1);
    sldsl_spec_add_positional(r, "grid", "cols");
    sldsl_spec_add_positional(r, "grid", "rows");
    add_container_props(r, "grid");

    sldsl_register_displayable(r, "side", SLDSL_CHILDREN_MANY, 1, -1);
    sldsl_spec_add_positional(r, "side", "positions");
    add_container_props(r, "side");

    sldsl_register_displayable(r, "viewport", SLDSL_CHILDREN_ONE, 1, -1);
    add_common_props(r, "viewport");
    sldsl_spec_add_property(r, "viewport", "scrollbars");
    sldsl_spec_add_property(r, "viewport", "mousewheel");
    sldsl_spec_add_property(r, "viewport", "draggable");
    sldsl_spec_add_property(r, "viewport", "viewport_xsize");
    sldsl_spec_add_property(r, "viewport", "viewport_ysize");
    sldsl_spec_add_property(r, "viewport", "scrollbar_spacing");

    sldsl_register_displayable(r, "vpgrid", SLDSL_CHILDREN_MANY, 1, -1);
    sldsl_spec_copy_properties(r, "vpgrid", "viewport");
    sldsl_spec_add_positional(r, "vpgrid", "cols");
    sldsl_spec_add_positional(r, "vpgrid", "rows");

    sldsl_register_displayable(r, "bar", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_spec_add_property_group(r, "bar", "bar", "");
    add_common_props(r, "bar");

    sldsl_register_displayable(r, "vbar", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_spec_copy_properties(r, "vbar", "bar");

    sldsl_register_displayable(r, "input", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_spec_add_property_group(r, "input", "text", "");
    add_common_props(r, "input");
    sldsl_spec_add_property(r, "input", "value");
    sldsl_spec_add_property(r, "input", "default");
    sldsl_spec_add_property(r, "input", "length");
    sldsl_spec_add_property(r, "input", "allow");
    sldsl_spec_add_property(r, "input", "exclude");

    sldsl_register_displayable(r, "imagemap", SLDSL_CHILDREN_MANY, 1, -1);
    add_common_props(r, "imagemap");
    sldsl_spec_add_property(r, "imagemap", "ground");
    sldsl_spec_add_property(r, "imagemap", "hover");
    sldsl_spec_add_property(r, "imagemap", "idle");

    sldsl_register_displayable(r, "hotspot", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_spec_add_positional(r, "hotspot", "area");
    sldsl_spec_add_property_group(r, "hotspot", "button", "");
    add_common_props(r, "hotspot");

    sldsl_register_displayable(r, "hotbar", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_spec_add_positional(r, "hotbar", "area");
    sldsl_spec_add_property_group(r, "hotbar", "bar", "");
    add_common_props(r, "hotbar");

    sldsl_register_displayable(r, "imagebutton", SLDSL_CHILDREN_NONE, 1, -1);
    add_buttonish_props(r, "imagebutton");
    sldsl_spec_add_property_group(r, "imagebutton", "window", "");
    sldsl_spec_add_property(r, "imagebutton", "auto");
    sldsl_spec_add_property(r, "imagebutton", "idle");
    sldsl_spec_add_property(r, "imagebutton", "hover");
    sldsl_spec_add_property(r, "imagebutton", "insensitive");
    sldsl_spec_add_property(r, "imagebutton", "selected_idle");
    sldsl_spec_add_property(r, "imagebutton", "selected_hover");
    sldsl_spec_add_property(r, "imagebutton", "selected_insensitive");

    sldsl_register_displayable(r, "timer", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_spec_add_positional(r, "timer", "seconds");
    sldsl_spec_add_property(r, "timer", "action");
    sldsl_spec_add_property(r, "timer", "repeat");

    sldsl_register_displayable(r, "key", SLDSL_CHILDREN_NONE, 1, -1);
    sldsl_spec_add_positional(r, "key", "keysym");
    sldsl_spec_add_property(r, "key", "action");

    sldsl_register_displayable(r, "mousearea", SLDSL_CHILDREN_NONE, 1, -1);
    add_common_props(r, "mousearea");
    sldsl_spec_add_property(r, "mousearea", "hovered");
    sldsl_spec_add_property(r, "mousearea", "unhovered");

    sldsl_register_displayable(r, "dismiss", SLDSL_CHILDREN_NONE, 1, -1);
    add_common_props(r, "dismiss");
    sldsl_spec_add_property(r, "dismiss", "action");

    sldsl_register_displayable(r, "nearrect", SLDSL_CHILDREN_ONE, 1, -1);
    add_common_props(r, "nearrect");
    sldsl_spec_add_property(r, "nearrect", "rect");
    sldsl_spec_add_property(r, "nearrect", "focus");
    sldsl_spec_add_property(r, "nearrect", "preferred_side");
    sldsl_spec_add_property(r, "nearrect", "prefer_top");
    sldsl_spec_add_property(r, "nearrect", "invert_offsets");

    sldsl_register_displayable(r, "drag", SLDSL_CHILDREN_ONE, 1, -1);
    add_common_props(r, "drag");
    sldsl_spec_add_property(r, "drag", "drag_name");
    sldsl_spec_add_property(r, "drag", "draggable");
    sldsl_spec_add_property(r, "drag", "droppable");
    sldsl_spec_add_property(r, "drag", "drag_handle");
    sldsl_spec_add_property(r, "drag", "drag_joined");

    sldsl_register_displayable(r, "draggroup", SLDSL_CHILDREN_MANY, 1, -1);
    add_common_props(r, "draggroup");

    sldsl_register_displayable(r, "transform", SLDSL_CHILDREN_ONE, 1, -1);
    add_common_props(r, "transform");

    sldsl_register_displayable(r, "areapicker", SLDSL_CHILDREN_NONE, 1, -1);
    add_common_props(r, "areapicker");
}
