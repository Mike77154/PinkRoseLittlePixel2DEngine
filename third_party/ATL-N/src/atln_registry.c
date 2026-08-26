#include "atln/atln_registry.h"

static ATLN_Bool atln_cstr_eq_span(const char *a, ATLN_Span b)
{
    int i;
    if (a == 0 || b.ptr == 0) {
        return ATLN_FALSE;
    }
    i = 0;
    while (a[i] != '\0' && i < b.len) {
        if (a[i] != b.ptr[i]) {
            return ATLN_FALSE;
        }
        i = i + 1;
    }
    if (a[i] == '\0' && i == b.len) {
        return ATLN_TRUE;
    }
    return ATLN_FALSE;
}

static ATLN_Bool atln_in_cstr_list(const char **items, int count, ATLN_Span name)
{
    int i;
    if (items == 0) {
        return ATLN_FALSE;
    }
    i = 0;
    while (i < count) {
        if (atln_cstr_eq_span(items[i], name)) {
            return ATLN_TRUE;
        }
        i = i + 1;
    }
    return ATLN_FALSE;
}

static const char *atln_core_properties[] = {
    "pos", "xpos", "ypos", "anchor", "xanchor", "yanchor", "align", "xalign", "yalign",
    "offset", "xoffset", "yoffset", "xycenter", "xcenter", "ycenter", "subpixel",
    "rotate", "rotate_pad", "transform_anchor", "zoom", "xzoom", "yzoom", "nearest",
    "alpha", "additive", "matrixcolor", "blur", "around", "angle", "radius", "anchoraround",
    "crop", "corner1", "corner2", "xysize", "xsize", "ysize", "fit", "tile", "pan",
    "delay", "events", "fps", "show_cancels_hide", "perspective", "point_to", "orientation", "gl_depth", "fov", "clipping", "focus_mask", "modal", "alt",
    "xrotate", "yrotate", "zrotate", "matrixanchor", "matrixtransform", "zpos", "zzoom",
    "blend", "mesh", "mesh_pad", "shader", "u_model_size", "u_lod_bias", "u_time", "child", "old_widget", "new_widget",
    "alignaround", "crop_relative", "size", "maxsize", "xtile", "ytile", "xpan", "ypan", "matrixcolor", "model", "texture", "textures", "flatten"
};

static const char *atln_core_warpers[] = {
    "pause", "instant", "linear", "ease", "easein", "easeout",
    "ease_back", "ease_bounce", "ease_circ", "ease_cubic", "ease_elastic", "ease_expo", "ease_quad", "ease_quart", "ease_quint",
    "easein_back", "easein_bounce", "easein_circ", "easein_cubic", "easein_elastic", "easein_expo", "easein_quad", "easein_quart", "easein_quint",
    "easeout_back", "easeout_bounce", "easeout_circ", "easeout_cubic", "easeout_elastic", "easeout_expo", "easeout_quad", "easeout_quart", "easeout_quint"
};

static const char *atln_core_events[] = {
    "start", "show", "replace", "hide", "replaced", "hover", "idle", "selected_hover", "selected_idle", "insensitive", "selected_insensitive", "default"
};

void atln_registry_init(ATLN_Registry *registry)
{
    if (registry == 0) {
        return;
    }
    registry->extensions = 0;
    registry->strict_renpy = ATLN_FALSE;
}

void atln_registry_set_extensions(ATLN_Registry *registry, const ATLN_ExtensionTable *extensions)
{
    if (registry == 0) {
        return;
    }
    registry->extensions = extensions;
}

void atln_registry_set_strict_renpy(ATLN_Registry *registry, ATLN_Bool strict_renpy)
{
    if (registry == 0) {
        return;
    }
    registry->strict_renpy = strict_renpy;
}

ATLN_Bool atln_registry_is_core_property(ATLN_Span name)
{
    if (name.len >= 2 && name.ptr != 0 && name.ptr[0] == 'u' && name.ptr[1] == '_') {
        return ATLN_TRUE;
    }
    return atln_in_cstr_list(atln_core_properties, (int) (sizeof(atln_core_properties) / sizeof(atln_core_properties[0])), name);
}

ATLN_Bool atln_registry_is_property(const ATLN_Registry *registry, ATLN_Span name)
{
    if (atln_registry_is_core_property(name)) {
        return ATLN_TRUE;
    }
    if (registry != 0 && registry->extensions != 0) {
        return atln_in_cstr_list(registry->extensions->properties, registry->extensions->property_count, name);
    }
    return ATLN_FALSE;
}

ATLN_Bool atln_registry_is_core_warper(ATLN_Span name)
{
    return atln_in_cstr_list(atln_core_warpers, (int) (sizeof(atln_core_warpers) / sizeof(atln_core_warpers[0])), name);
}

ATLN_Bool atln_registry_is_warper(const ATLN_Registry *registry, ATLN_Span name)
{
    if (atln_registry_is_core_warper(name)) {
        return ATLN_TRUE;
    }
    if (registry != 0 && registry->extensions != 0) {
        return atln_in_cstr_list(registry->extensions->warpers, registry->extensions->warper_count, name);
    }
    return ATLN_FALSE;
}

ATLN_Bool atln_registry_is_core_event(ATLN_Span name)
{
    return atln_in_cstr_list(atln_core_events, (int) (sizeof(atln_core_events) / sizeof(atln_core_events[0])), name);
}
