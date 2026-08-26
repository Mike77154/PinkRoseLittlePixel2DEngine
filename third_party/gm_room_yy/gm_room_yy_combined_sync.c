#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>

#include "gm_room_yy_order_patcher.h"

#ifndef GMYY_FILE_CAP
#define GMYY_FILE_CAP (1024L * 1024L * 4L)
#endif

#ifndef GMYY_ID_CAP
#define GMYY_ID_CAP 128
#endif

#ifndef GMYY_ROOT_MEMBER_CAP
#define GMYY_ROOT_MEMBER_CAP 256
#endif

#ifndef GMYY_BOOLTXT_CAP
#define GMYY_BOOLTXT_CAP 16
#endif

typedef enum gm_order_kind {
    GM_ORDER_KIND_UNKNOWN = 0,
    GM_ORDER_KIND_OBJECTS = 1,
    GM_ORDER_KIND_IDS = 2
} gm_order_kind;

typedef struct gm_instance_meta2 {
    char name[GMYY_NAME_CAP];
    char id[GMYY_ID_CAP];
    int has_creation_key;
    int has_pre_key;
    int has_has_creation_code;
    int has_creation_code_file;
    int creation_code_file_nonempty;
    char creation_code_file[GMYY_PATH_CAP];
    int has_properties_array;
    int properties_nonempty;
    int has_pre_creation_field;
    int has_property_overrides;
    int property_overrides_nonempty;
    int has_visual_entry;
    int visual_order_index;
} gm_instance_meta2;

typedef struct gm_room_meta2 {
    gm_instance_meta2 instances[GMYY_MAX_INSTANCES];
    int instance_count;

    char raw_order_names[GMYY_MAX_INSTANCES][GMYY_NAME_CAP];
    char raw_order_ids[GMYY_MAX_INSTANCES][GMYY_ID_CAP];
    int raw_order_count;

    int existing_order[GMYY_MAX_INSTANCES];
    int existing_order_count;
    int dropped_existing_entries;

    gm_order_kind kind;
    int style_hint_new;
    int has_order_array;
    int has_inherit_creation_order;
    int inherit_creation_order;

    int has_room_creation_code_file;
    int room_creation_code_file_nonempty;
    char room_creation_code_file[GMYY_PATH_CAP];
    int has_room_inherit_code;
    int room_inherit_code;

    char room_path[GMYY_PATH_CAP];
    int used_object_order_fallback;
} gm_room_meta2;

typedef struct gm_root_member_span {
    char key[GMYY_NAME_CAP];
    long start;
    long end;
} gm_root_member_span;

typedef struct gm_json_parser2 {
    const char *buf;
    long len;
    long pos;
    char err[GMYY_ERR_CAP];
} gm_json_parser2;

static void gm2_set_error(char *dst, const char *msg)
{
    if (dst != NULL && dst[0] == '\0') {
        strncpy(dst, msg, GMYY_ERR_CAP - 1);
        dst[GMYY_ERR_CAP - 1] = '\0';
    }
}

static void gm2_format(char *dst, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsprintf(dst, fmt, ap);
    va_end(ap);
}

static void gm2_copy_str(char *dst, int cap, const char *src)
{
    if (cap <= 0) return;
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    strncpy(dst, src, (size_t)(cap - 1));
    dst[cap - 1] = '\0';
}

static int gm2_streq(const char *a, const char *b)
{
    return strcmp(a, b) == 0;
}

static int gm2_file_exists(const char *path)
{
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) return 0;
    fclose(fp);
    return 1;
}

static long gm2_read_file(const char *path, char *buf, long cap, char *err)
{
    FILE *fp;
    long nread;

    fp = fopen(path, "rb");
    if (fp == NULL) {
        gm2_set_error(err, "could not open input file");
        return -1;
    }
    nread = (long)fread(buf, 1, (size_t)(cap - 1), fp);
    if (ferror(fp)) {
        fclose(fp);
        gm2_set_error(err, "failed while reading input file");
        return -1;
    }
    fclose(fp);
    if (nread >= cap - 1) {
        gm2_set_error(err, "input file exceeds fixed buffer size");
        return -1;
    }
    buf[nread] = '\0';
    return nread;
}

static void gm2_json_init(gm_json_parser2 *p, const char *buf, long len)
{
    memset(p, 0, sizeof(*p));
    p->buf = buf;
    p->len = len;
}

static int gm2_json_eof(gm_json_parser2 *p)
{
    return p->pos >= p->len;
}

static char gm2_json_peek(gm_json_parser2 *p)
{
    if (gm2_json_eof(p)) return '\0';
    return p->buf[p->pos];
}

static char gm2_json_get(gm_json_parser2 *p)
{
    if (gm2_json_eof(p)) return '\0';
    return p->buf[p->pos++];
}

static void gm2_json_skip_ws(gm_json_parser2 *p)
{
    while (!gm2_json_eof(p)) {
        char c = gm2_json_peek(p);
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') p->pos++;
        else break;
    }
}

static int gm2_json_expect(gm_json_parser2 *p, char expected)
{
    gm2_json_skip_ws(p);
    if (gm2_json_peek(p) != expected) {
        gm2_format(p->err, "expected '%c' near byte %ld", expected, p->pos);
        return 0;
    }
    p->pos++;
    return 1;
}

static int gm2_json_read_hex4(gm_json_parser2 *p, unsigned int *out)
{
    int i;
    unsigned int v = 0;
    for (i = 0; i < 4; ++i) {
        char c = gm2_json_get(p);
        if (c >= '0' && c <= '9') v = (v << 4) | (unsigned int)(c - '0');
        else if (c >= 'a' && c <= 'f') v = (v << 4) | (unsigned int)(10 + c - 'a');
        else if (c >= 'A' && c <= 'F') v = (v << 4) | (unsigned int)(10 + c - 'A');
        else {
            gm2_format(p->err, "invalid unicode escape near byte %ld", p->pos);
            return 0;
        }
    }
    *out = v;
    return 1;
}

static int gm2_json_parse_string(gm_json_parser2 *p, char *out, int cap)
{
    int n = 0;
    gm2_json_skip_ws(p);
    if (gm2_json_peek(p) != '"') {
        gm2_format(p->err, "expected string near byte %ld", p->pos);
        return 0;
    }
    p->pos++;
    while (!gm2_json_eof(p)) {
        char c = gm2_json_get(p);
        if (c == '"') {
            if (cap > 0) {
                if (n >= cap) out[cap - 1] = '\0';
                else out[n] = '\0';
            }
            return 1;
        }
        if (c == '\\') {
            char e = gm2_json_get(p);
            switch (e) {
                case '"': c = '"'; break;
                case '\\': c = '\\'; break;
                case '/': c = '/'; break;
                case 'b': c = '\b'; break;
                case 'f': c = '\f'; break;
                case 'n': c = '\n'; break;
                case 'r': c = '\r'; break;
                case 't': c = '\t'; break;
                case 'u':
                {
                    unsigned int cp;
                    if (!gm2_json_read_hex4(p, &cp)) return 0;
                    c = (cp < 128U) ? (char)cp : '?';
                }
                break;
                default:
                    gm2_format(p->err, "bad escape near byte %ld", p->pos);
                    return 0;
            }
        }
        if (cap > 0 && n < cap - 1) out[n] = c;
        n++;
    }
    gm2_format(p->err, "unterminated string near byte %ld", p->pos);
    return 0;
}

static int gm2_json_skip_number(gm_json_parser2 *p)
{
    char c = gm2_json_peek(p);
    if (c == '-') p->pos++;
    while (!gm2_json_eof(p)) {
        c = gm2_json_peek(p);
        if (!isdigit((unsigned char)c)) break;
        p->pos++;
    }
    if (gm2_json_peek(p) == '.') {
        p->pos++;
        while (!gm2_json_eof(p)) {
            c = gm2_json_peek(p);
            if (!isdigit((unsigned char)c)) break;
            p->pos++;
        }
    }
    c = gm2_json_peek(p);
    if (c == 'e' || c == 'E') {
        p->pos++;
        c = gm2_json_peek(p);
        if (c == '+' || c == '-') p->pos++;
        while (!gm2_json_eof(p)) {
            c = gm2_json_peek(p);
            if (!isdigit((unsigned char)c)) break;
            p->pos++;
        }
    }
    return 1;
}

static int gm2_json_skip_literal(gm_json_parser2 *p, const char *lit)
{
    while (*lit != '\0') {
        if (gm2_json_get(p) != *lit) {
            gm2_format(p->err, "bad literal near byte %ld", p->pos);
            return 0;
        }
        lit++;
    }
    return 1;
}

static int gm2_json_skip_value(gm_json_parser2 *p);

static int gm2_json_skip_array(gm_json_parser2 *p)
{
    if (!gm2_json_expect(p, '[')) return 0;
    gm2_json_skip_ws(p);
    if (gm2_json_peek(p) == ']') {
        p->pos++;
        return 1;
    }
    while (!gm2_json_eof(p)) {
        if (!gm2_json_skip_value(p)) return 0;
        gm2_json_skip_ws(p);
        if (gm2_json_peek(p) == ',') {
            p->pos++;
            gm2_json_skip_ws(p);
            if (gm2_json_peek(p) == ']') {
                p->pos++;
                return 1;
            }
            continue;
        }
        if (gm2_json_peek(p) == ']') {
            p->pos++;
            return 1;
        }
        gm2_format(p->err, "expected ',' or ']' near byte %ld", p->pos);
        return 0;
    }
    gm2_format(p->err, "unterminated array near byte %ld", p->pos);
    return 0;
}

static int gm2_json_skip_object(gm_json_parser2 *p)
{
    char key[GMYY_NAME_CAP];
    if (!gm2_json_expect(p, '{')) return 0;
    gm2_json_skip_ws(p);
    if (gm2_json_peek(p) == '}') {
        p->pos++;
        return 1;
    }
    while (!gm2_json_eof(p)) {
        if (!gm2_json_parse_string(p, key, sizeof(key))) return 0;
        if (!gm2_json_expect(p, ':')) return 0;
        if (!gm2_json_skip_value(p)) return 0;
        gm2_json_skip_ws(p);
        if (gm2_json_peek(p) == ',') {
            p->pos++;
            gm2_json_skip_ws(p);
            if (gm2_json_peek(p) == '}') {
                p->pos++;
                return 1;
            }
            continue;
        }
        if (gm2_json_peek(p) == '}') {
            p->pos++;
            return 1;
        }
        gm2_format(p->err, "expected ',' or '}' near byte %ld", p->pos);
        return 0;
    }
    gm2_format(p->err, "unterminated object near byte %ld", p->pos);
    return 0;
}

static int gm2_json_skip_value(gm_json_parser2 *p)
{
    gm2_json_skip_ws(p);
    switch (gm2_json_peek(p)) {
        case '{': return gm2_json_skip_object(p);
        case '[': return gm2_json_skip_array(p);
        case '"':
        {
            char tmp[2];
            return gm2_json_parse_string(p, tmp, sizeof(tmp));
        }
        case 't': return gm2_json_skip_literal(p, "true");
        case 'f': return gm2_json_skip_literal(p, "false");
        case 'n': return gm2_json_skip_literal(p, "null");
        default:
            if (gm2_json_peek(p) == '-' || isdigit((unsigned char)gm2_json_peek(p))) return gm2_json_skip_number(p);
            gm2_format(p->err, "unexpected value near byte %ld", p->pos);
            return 0;
    }
}

static int gm2_json_parse_boolish(gm_json_parser2 *p, int *out)
{
    gm2_json_skip_ws(p);
    if (gm2_json_peek(p) == 't') {
        if (!gm2_json_skip_literal(p, "true")) return 0;
        *out = 1;
        return 1;
    }
    if (gm2_json_peek(p) == 'f') {
        if (!gm2_json_skip_literal(p, "false")) return 0;
        *out = 0;
        return 1;
    }
    if (gm2_json_peek(p) == '0' || gm2_json_peek(p) == '1') {
        *out = (gm2_json_get(p) == '1');
        return 1;
    }
    gm2_format(p->err, "expected boolean near byte %ld", p->pos);
    return 0;
}

static int gm2_json_skip_array_with_nonempty(gm_json_parser2 *p, int *nonempty)
{
    if (!gm2_json_expect(p, '[')) return 0;
    gm2_json_skip_ws(p);
    if (gm2_json_peek(p) == ']') {
        p->pos++;
        *nonempty = 0;
        return 1;
    }
    *nonempty = 1;
    while (!gm2_json_eof(p)) {
        if (!gm2_json_skip_value(p)) return 0;
        gm2_json_skip_ws(p);
        if (gm2_json_peek(p) == ',') {
            p->pos++;
            gm2_json_skip_ws(p);
            if (gm2_json_peek(p) == ']') {
                p->pos++;
                return 1;
            }
            continue;
        }
        if (gm2_json_peek(p) == ']') {
            p->pos++;
            return 1;
        }
        gm2_format(p->err, "expected ',' or ']' near byte %ld", p->pos);
        return 0;
    }
    gm2_format(p->err, "unterminated array near byte %ld", p->pos);
    return 0;
}

static int gm2_meta_find_instance_by_name(gm_room_meta2 *m, const char *name)
{
    int i;
    for (i = 0; i < m->instance_count; ++i) {
        if (gm2_streq(m->instances[i].name, name)) return i;
    }
    return -1;
}

static int gm2_meta_find_instance_by_id(gm_room_meta2 *m, const char *id)
{
    int i;
    for (i = 0; i < m->instance_count; ++i) {
        if (m->instances[i].id[0] != '\0' && gm2_streq(m->instances[i].id, id)) return i;
    }
    return -1;
}

static int gm2_meta_add_instance(gm_room_meta2 *m, const gm_instance_meta2 *src, char *err)
{
    int idx = gm2_meta_find_instance_by_name(m, src->name);
    if (idx >= 0) {
        gm_instance_meta2 *dst = &m->instances[idx];
        if (dst->id[0] == '\0' && src->id[0] != '\0') gm2_copy_str(dst->id, (int)sizeof(dst->id), src->id);
        if (!dst->has_creation_code_file && src->has_creation_code_file) {
            dst->has_creation_code_file = 1;
            dst->creation_code_file_nonempty = src->creation_code_file_nonempty;
            gm2_copy_str(dst->creation_code_file, (int)sizeof(dst->creation_code_file), src->creation_code_file);
        }
        dst->has_creation_key |= src->has_creation_key;
        dst->has_pre_key |= src->has_pre_key;
        dst->has_has_creation_code |= src->has_has_creation_code;
        dst->has_properties_array |= src->has_properties_array;
        dst->properties_nonempty |= src->properties_nonempty;
        dst->has_pre_creation_field |= src->has_pre_creation_field;
        dst->has_property_overrides |= src->has_property_overrides;
        dst->property_overrides_nonempty |= src->property_overrides_nonempty;
        return 1;
    }
    if (m->instance_count >= GMYY_MAX_INSTANCES) {
        gm2_set_error(err, "too many instances for fixed buffer");
        return 0;
    }
    m->instances[m->instance_count] = *src;
    m->instance_count++;
    return 1;
}

static int gm2_parse_instance_object(gm_json_parser2 *p, gm_room_meta2 *m, char *err)
{
    char key[GMYY_NAME_CAP];
    gm_instance_meta2 inst;

    memset(&inst, 0, sizeof(inst));

    if (!gm2_json_expect(p, '{')) return 0;
    gm2_json_skip_ws(p);
    if (gm2_json_peek(p) == '}') {
        p->pos++;
        return 1;
    }

    while (!gm2_json_eof(p)) {
        if (!gm2_json_parse_string(p, key, sizeof(key))) return 0;
        if (!gm2_json_expect(p, ':')) return 0;

        if (gm2_streq(key, "name") || gm2_streq(key, "%Name") || gm2_streq(key, "name_with_no_file_rename")) {
            if (!gm2_json_parse_string(p, inst.name, (int)sizeof(inst.name))) return 0;
        } else if (gm2_streq(key, "id")) {
            if (!gm2_json_parse_string(p, inst.id, (int)sizeof(inst.id))) return 0;
        } else if (gm2_streq(key, "creationCodeFile")) {
            inst.has_creation_code_file = 1;
            if (!gm2_json_parse_string(p, inst.creation_code_file, (int)sizeof(inst.creation_code_file))) return 0;
            if (inst.creation_code_file[0] != '\0') {
                inst.creation_code_file_nonempty = 1;
                inst.has_creation_key = 1;
            }
        } else if (gm2_streq(key, "hasCreationCode")) {
            int flag;
            if (!gm2_json_parse_boolish(p, &flag)) return 0;
            inst.has_has_creation_code = 1;
            if (flag) inst.has_creation_key = 1;
        } else if (gm2_streq(key, "creationCode") || gm2_streq(key, "creation_code") || gm2_streq(key, "creationCodeType")) {
            inst.has_creation_key = 1;
            if (!gm2_json_skip_value(p)) return 0;
        } else if (gm2_streq(key, "preCreationCode") || gm2_streq(key, "pre_creation_code")) {
            inst.has_pre_key = 1;
            inst.has_pre_creation_field = 1;
            if (!gm2_json_skip_value(p)) return 0;
        } else if (gm2_streq(key, "properties")) {
            int nonempty = 0;
            inst.has_properties_array = 1;
            if (!gm2_json_skip_array_with_nonempty(p, &nonempty)) return 0;
            if (nonempty) {
                inst.properties_nonempty = 1;
                inst.has_pre_key = 1;
            }
        } else if (gm2_streq(key, "propertyOverrides") || gm2_streq(key, "propertiesOverridden")) {
            int nonempty2 = 0;
            inst.has_property_overrides = 1;
            if (!gm2_json_skip_array_with_nonempty(p, &nonempty2)) return 0;
            if (nonempty2) {
                inst.property_overrides_nonempty = 1;
                inst.has_pre_key = 1;
            }
        } else {
            if (!gm2_json_skip_value(p)) return 0;
        }

        gm2_json_skip_ws(p);
        if (gm2_json_peek(p) == ',') {
            p->pos++;
            gm2_json_skip_ws(p);
            if (gm2_json_peek(p) == '}') {
                p->pos++;
                break;
            }
            continue;
        }
        if (gm2_json_peek(p) == '}') {
            p->pos++;
            break;
        }
        gm2_format(p->err, "expected ',' or '}' near byte %ld", p->pos);
        return 0;
    }

    if (inst.name[0] == '\0' && inst.id[0] != '\0') gm2_copy_str(inst.name, (int)sizeof(inst.name), inst.id);

    if (inst.name[0] != '\0') {
        if (!gm2_meta_add_instance(m, &inst, err)) {
            gm2_format(p->err, "%s", err);
            return 0;
        }
    }
    return 1;
}

static int gm2_parse_instances_array(gm_json_parser2 *p, gm_room_meta2 *m, char *err)
{
    if (!gm2_json_expect(p, '[')) return 0;
    gm2_json_skip_ws(p);
    if (gm2_json_peek(p) == ']') {
        p->pos++;
        return 1;
    }
    while (!gm2_json_eof(p)) {
        gm2_json_skip_ws(p);
        if (gm2_json_peek(p) == '{') {
            if (!gm2_parse_instance_object(p, m, err)) return 0;
        } else {
            if (!gm2_json_skip_value(p)) return 0;
        }
        gm2_json_skip_ws(p);
        if (gm2_json_peek(p) == ',') {
            p->pos++;
            gm2_json_skip_ws(p);
            if (gm2_json_peek(p) == ']') {
                p->pos++;
                return 1;
            }
            continue;
        }
        if (gm2_json_peek(p) == ']') {
            p->pos++;
            return 1;
        }
        gm2_format(p->err, "expected ',' or ']' near byte %ld", p->pos);
        return 0;
    }
    gm2_format(p->err, "unterminated instances array near byte %ld", p->pos);
    return 0;
}

static int gm2_parse_layers_array(gm_json_parser2 *p, gm_room_meta2 *m, char *err);

static int gm2_parse_layer_object(gm_json_parser2 *p, gm_room_meta2 *m, char *err)
{
    char key[GMYY_NAME_CAP];
    if (!gm2_json_expect(p, '{')) return 0;
    gm2_json_skip_ws(p);
    if (gm2_json_peek(p) == '}') {
        p->pos++;
        return 1;
    }
    while (!gm2_json_eof(p)) {
        if (!gm2_json_parse_string(p, key, sizeof(key))) return 0;
        if (!gm2_json_expect(p, ':')) return 0;
        if (gm2_streq(key, "instances")) {
            if (!gm2_parse_instances_array(p, m, err)) return 0;
        } else if (gm2_streq(key, "layers")) {
            if (!gm2_parse_layers_array(p, m, err)) return 0;
        } else {
            if (!gm2_json_skip_value(p)) return 0;
        }
        gm2_json_skip_ws(p);
        if (gm2_json_peek(p) == ',') {
            p->pos++;
            gm2_json_skip_ws(p);
            if (gm2_json_peek(p) == '}') {
                p->pos++;
                return 1;
            }
            continue;
        }
        if (gm2_json_peek(p) == '}') {
            p->pos++;
            return 1;
        }
        gm2_format(p->err, "expected ',' or '}' near byte %ld", p->pos);
        return 0;
    }
    gm2_format(p->err, "unterminated layer object near byte %ld", p->pos);
    return 0;
}

static int gm2_parse_layers_array(gm_json_parser2 *p, gm_room_meta2 *m, char *err)
{
    if (!gm2_json_expect(p, '[')) return 0;
    gm2_json_skip_ws(p);
    if (gm2_json_peek(p) == ']') {
        p->pos++;
        return 1;
    }
    while (!gm2_json_eof(p)) {
        gm2_json_skip_ws(p);
        if (gm2_json_peek(p) == '{') {
            if (!gm2_parse_layer_object(p, m, err)) return 0;
        } else {
            if (!gm2_json_skip_value(p)) return 0;
        }
        gm2_json_skip_ws(p);
        if (gm2_json_peek(p) == ',') {
            p->pos++;
            gm2_json_skip_ws(p);
            if (gm2_json_peek(p) == ']') {
                p->pos++;
                return 1;
            }
            continue;
        }
        if (gm2_json_peek(p) == ']') {
            p->pos++;
            return 1;
        }
        gm2_format(p->err, "expected ',' or ']' near byte %ld", p->pos);
        return 0;
    }
    gm2_format(p->err, "unterminated layers array near byte %ld", p->pos);
    return 0;
}

static int gm2_parse_creation_order_objects(gm_json_parser2 *p, gm_room_meta2 *m)
{
    char key[GMYY_NAME_CAP];
    if (!gm2_json_expect(p, '[')) return 0;
    gm2_json_skip_ws(p);
    if (gm2_json_peek(p) == ']') {
        p->pos++;
        return 1;
    }
    while (!gm2_json_eof(p)) {
        char entry_name[GMYY_NAME_CAP];
        char entry_path[GMYY_PATH_CAP];
        entry_name[0] = '\0';
        entry_path[0] = '\0';
        if (!gm2_json_expect(p, '{')) return 0;
        gm2_json_skip_ws(p);
        if (gm2_json_peek(p) == '}') {
            p->pos++;
        } else {
            while (!gm2_json_eof(p)) {
                if (!gm2_json_parse_string(p, key, sizeof(key))) return 0;
                if (!gm2_json_expect(p, ':')) return 0;
                if (gm2_streq(key, "name") || gm2_streq(key, "%Name")) {
                    if (!gm2_json_parse_string(p, entry_name, sizeof(entry_name))) return 0;
                } else if (gm2_streq(key, "path")) {
                    if (!gm2_json_parse_string(p, entry_path, sizeof(entry_path))) return 0;
                } else {
                    if (!gm2_json_skip_value(p)) return 0;
                }
                gm2_json_skip_ws(p);
                if (gm2_json_peek(p) == ',') {
                    p->pos++;
                    gm2_json_skip_ws(p);
                    if (gm2_json_peek(p) == '}') {
                        p->pos++;
                        break;
                    }
                    continue;
                }
                if (gm2_json_peek(p) == '}') {
                    p->pos++;
                    break;
                }
                gm2_format(p->err, "expected ',' or '}' near byte %ld", p->pos);
                return 0;
            }
        }
        if (entry_name[0] != '\0' && m->raw_order_count < GMYY_MAX_INSTANCES) {
            gm2_copy_str(m->raw_order_names[m->raw_order_count], GMYY_NAME_CAP, entry_name);
            m->raw_order_count++;
        }
        if (m->room_path[0] == '\0' && entry_path[0] != '\0') gm2_copy_str(m->room_path, (int)sizeof(m->room_path), entry_path);
        gm2_json_skip_ws(p);
        if (gm2_json_peek(p) == ',') {
            p->pos++;
            gm2_json_skip_ws(p);
            if (gm2_json_peek(p) == ']') {
                p->pos++;
                return 1;
            }
            continue;
        }
        if (gm2_json_peek(p) == ']') {
            p->pos++;
            return 1;
        }
        gm2_format(p->err, "expected ',' or ']' near byte %ld", p->pos);
        return 0;
    }
    gm2_format(p->err, "unterminated instanceCreationOrder array near byte %ld", p->pos);
    return 0;
}

static int gm2_parse_creation_order_ids(gm_json_parser2 *p, gm_room_meta2 *m)
{
    if (!gm2_json_expect(p, '[')) return 0;
    gm2_json_skip_ws(p);
    if (gm2_json_peek(p) == ']') {
        p->pos++;
        return 1;
    }
    while (!gm2_json_eof(p)) {
        char id[GMYY_ID_CAP];
        if (!gm2_json_parse_string(p, id, sizeof(id))) return 0;
        if (m->raw_order_count < GMYY_MAX_INSTANCES) gm2_copy_str(m->raw_order_ids[m->raw_order_count++], GMYY_ID_CAP, id);
        gm2_json_skip_ws(p);
        if (gm2_json_peek(p) == ',') {
            p->pos++;
            gm2_json_skip_ws(p);
            if (gm2_json_peek(p) == ']') {
                p->pos++;
                return 1;
            }
            continue;
        }
        if (gm2_json_peek(p) == ']') {
            p->pos++;
            return 1;
        }
        gm2_format(p->err, "expected ',' or ']' near byte %ld", p->pos);
        return 0;
    }
    gm2_format(p->err, "unterminated instanceCreationOrderIDs array near byte %ld", p->pos);
    return 0;
}

static int gm2_parse_room_meta(gm_json_parser2 *p, gm_room_meta2 *m, char *err)
{
    char key[GMYY_NAME_CAP];
    memset(m, 0, sizeof(*m));
    if (!gm2_json_expect(p, '{')) {
        gm2_set_error(err, p->err);
        return 0;
    }
    gm2_json_skip_ws(p);
    if (gm2_json_peek(p) == '}') {
        p->pos++;
        return 1;
    }
    while (!gm2_json_eof(p)) {
        if (!gm2_json_parse_string(p, key, sizeof(key))) {
            gm2_set_error(err, p->err);
            return 0;
        }
        if (!gm2_json_expect(p, ':')) {
            gm2_set_error(err, p->err);
            return 0;
        }
        if (gm2_streq(key, "$GMRoom") || gm2_streq(key, "%Name")) {
            m->style_hint_new = 1;
            if (!gm2_json_skip_value(p)) { gm2_set_error(err, p->err); return 0; }
        } else if (gm2_streq(key, "instanceCreationOrder")) {
            m->kind = GM_ORDER_KIND_OBJECTS;
            m->has_order_array = 1;
            if (!gm2_parse_creation_order_objects(p, m)) { gm2_set_error(err, p->err); return 0; }
        } else if (gm2_streq(key, "instanceCreationOrderIDs")) {
            m->kind = GM_ORDER_KIND_IDS;
            m->has_order_array = 1;
            if (!gm2_parse_creation_order_ids(p, m)) { gm2_set_error(err, p->err); return 0; }
        } else if (gm2_streq(key, "inheritCreationOrder")) {
            m->has_inherit_creation_order = 1;
            if (!gm2_json_parse_boolish(p, &m->inherit_creation_order)) { gm2_set_error(err, p->err); return 0; }
        } else if (gm2_streq(key, "creationCodeFile")) {
            m->has_room_creation_code_file = 1;
            if (!gm2_json_parse_string(p, m->room_creation_code_file, (int)sizeof(m->room_creation_code_file))) { gm2_set_error(err, p->err); return 0; }
            if (m->room_creation_code_file[0] != '\0') m->room_creation_code_file_nonempty = 1;
        } else if (gm2_streq(key, "inheritCode")) {
            m->has_room_inherit_code = 1;
            if (!gm2_json_parse_boolish(p, &m->room_inherit_code)) { gm2_set_error(err, p->err); return 0; }
        } else if (gm2_streq(key, "layers")) {
            if (!gm2_parse_layers_array(p, m, err)) {
                if (err[0] == '\0') gm2_set_error(err, p->err);
                return 0;
            }
        } else {
            if (!gm2_json_skip_value(p)) { gm2_set_error(err, p->err); return 0; }
        }
        gm2_json_skip_ws(p);
        if (gm2_json_peek(p) == ',') {
            p->pos++;
            gm2_json_skip_ws(p);
            if (gm2_json_peek(p) == '}') {
                p->pos++;
                break;
            }
            continue;
        }
        if (gm2_json_peek(p) == '}') {
            p->pos++;
            break;
        }
        gm2_format(err, "expected ',' or '}' near byte %ld", p->pos);
        return 0;
    }
    return 1;
}

static void gm2_guess_room_path(const char *input_path, char *out, int cap)
{
    int i;
    int len = (int)strlen(input_path);
    char tmp[GMYY_PATH_CAP];
    const char *start;
    if (len >= GMYY_PATH_CAP) len = GMYY_PATH_CAP - 1;
    for (i = 0; i < len; ++i) tmp[i] = (input_path[i] == '\\') ? '/' : input_path[i];
    tmp[len] = '\0';
    start = strstr(tmp, "/rooms/");
    if (start != NULL) start++;
    else if (strncmp(tmp, "rooms/", 6) == 0) start = tmp;
    else start = tmp;
    gm2_copy_str(out, cap, start);
}

static void gm2_room_dir_from_room_path(const char *room_file, char *out, int cap)
{
    int i, last = -1;
    for (i = 0; room_file[i] != '\0'; ++i) if (room_file[i] == '/' || room_file[i] == '\\') last = i;
    if (last < 0) {
        gm2_copy_str(out, cap, ".");
        return;
    }
    if (last >= cap) last = cap - 1;
    strncpy(out, room_file, (size_t)last);
    out[last] = '\0';
}

static void gm2_project_root_from_room_file(const char *room_file, char *out, int cap)
{
    int i;
    char tmp[GMYY_PATH_CAP * 2];
    int len = (int)strlen(room_file);
    if (len >= (int)sizeof(tmp)) len = (int)sizeof(tmp) - 1;
    for (i = 0; i < len; ++i) tmp[i] = (room_file[i] == '\\') ? '/' : room_file[i];
    tmp[len] = '\0';
    {
        char *p = strstr(tmp, "/rooms/");
        if (p == NULL && strncmp(tmp, "rooms/", 6) == 0) p = tmp;
        if (p != NULL) {
            *p = '\0';
            if (tmp[0] == '\0') gm2_copy_str(out, cap, ".");
            else gm2_copy_str(out, cap, tmp);
            return;
        }
    }
    gm2_room_dir_from_room_path(room_file, out, cap);
}

static void gm2_join_path(char *out, int cap, const char *a, const char *b)
{
    int alen;
    if (a == NULL || a[0] == '\0') {
        gm2_copy_str(out, cap, b);
        return;
    }
    gm2_copy_str(out, cap, a);
    alen = (int)strlen(out);
    if (alen > 0 && out[alen - 1] != '/' && out[alen - 1] != '\\') {
        if (alen + 1 < cap) {
            out[alen++] = '/';
            out[alen] = '\0';
        }
    }
    if (alen < cap - 1) {
        strncat(out, b, (size_t)(cap - 1 - alen));
        out[cap - 1] = '\0';
    }
}

static void gm2_resolve_macro_path(const char *room_file, const char *in_path, char *out, int cap)
{
    char project_root[GMYY_PATH_CAP];
    char room_dir[GMYY_PATH_CAP];
    if (strncmp(in_path, "${project_dir}/", 15) == 0) {
        gm2_project_root_from_room_file(room_file, project_root, (int)sizeof(project_root));
        gm2_join_path(out, cap, project_root, in_path + 15);
    } else if (in_path[0] == '/' || (isalpha((unsigned char)in_path[0]) && in_path[1] == ':')) {
        gm2_copy_str(out, cap, in_path);
    } else {
        gm2_room_dir_from_room_path(room_file, room_dir, (int)sizeof(room_dir));
        gm2_join_path(out, cap, room_dir, in_path);
    }
}

static void gm2_meta_resolve_kind_and_path(gm_room_meta2 *m, const char *room_file)
{
    int i;
    int all_ids_present = 1;
    if (m->kind == GM_ORDER_KIND_UNKNOWN) {
        m->kind = GM_ORDER_KIND_OBJECTS;
    }
    for (i = 0; i < m->instance_count; ++i) {
        if (m->instances[i].id[0] == '\0') {
            all_ids_present = 0;
            break;
        }
    }
    if (m->kind == GM_ORDER_KIND_IDS && !all_ids_present) {
        m->kind = GM_ORDER_KIND_OBJECTS;
        m->used_object_order_fallback = 1;
    }
    if (m->kind == GM_ORDER_KIND_OBJECTS && m->room_path[0] == '\0') {
        gm2_guess_room_path(room_file, m->room_path, (int)sizeof(m->room_path));
    }
}

static void gm2_meta_build_existing_order(gm_room_meta2 *m)
{
    int used[GMYY_MAX_INSTANCES];
    int i;
    for (i = 0; i < GMYY_MAX_INSTANCES; ++i) used[i] = 0;
    m->existing_order_count = 0;
    m->dropped_existing_entries = 0;
    if (m->kind == GM_ORDER_KIND_OBJECTS) {
        for (i = 0; i < m->raw_order_count; ++i) {
            int idx = gm2_meta_find_instance_by_name(m, m->raw_order_names[i]);
            if (idx >= 0 && !used[idx]) {
                m->existing_order[m->existing_order_count++] = idx;
                used[idx] = 1;
            } else {
                m->dropped_existing_entries++;
            }
        }
    } else if (m->kind == GM_ORDER_KIND_IDS) {
        for (i = 0; i < m->raw_order_count; ++i) {
            int idx2 = gm2_meta_find_instance_by_id(m, m->raw_order_ids[i]);
            if (idx2 >= 0 && !used[idx2]) {
                m->existing_order[m->existing_order_count++] = idx2;
                used[idx2] = 1;
            } else {
                m->dropped_existing_entries++;
            }
        }
    }
    for (i = 0; i < m->instance_count; ++i) {
        if (!used[i]) m->existing_order[m->existing_order_count++] = i;
    }
}

static int gm2_build_visual_order(gm_room_meta2 *m, int *out_order, int *out_count, char *err)
{
    int i;
    (void)err;
    *out_count = 0;
    for (i = 0; i < m->instance_count; ++i) {
        m->instances[i].has_visual_entry = 1;
        m->instances[i].visual_order_index = *out_count;
        out_order[*out_count] = i;
        (*out_count)++;
    }
    return 1;
}

static void gm2_write_json_string(FILE *out, const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    fputc('"', out);
    while (*p != 0) {
        unsigned char c = *p++;
        switch (c) {
            case '\\': fputs("\\\\", out); break;
            case '"': fputs("\\\"", out); break;
            case '\n': fputs("\\n", out); break;
            case '\r': fputs("\\r", out); break;
            case '\t': fputs("\\t", out); break;
            default:
                if (c < 32U) fprintf(out, "\\u%04X", (unsigned int)c);
                else fputc((int)c, out);
                break;
        }
    }
    fputc('"', out);
}

static void gm2_emit_creation_order(FILE *out, const gm_room_meta2 *m, const int *order, int order_count)
{
    int i;
    fputs("[\n", out);
    for (i = 0; i < order_count; ++i) {
        int idx = order[i];
        fputs("    ", out);
        if (m->kind == GM_ORDER_KIND_IDS && m->instances[idx].id[0] != '\0') {
            gm2_write_json_string(out, m->instances[idx].id);
        } else {
            fputs("{\"name\":", out);
            gm2_write_json_string(out, m->instances[idx].name);
            fputs(",\"path\":", out);
            gm2_write_json_string(out, m->room_path);
            fputc('}', out);
        }
        if (i + 1 < order_count) fputc(',', out);
        fputc('\n', out);
    }
    fputs("  ]", out);
}

static int gm2_collect_root_members(const char *buf, long len, gm_root_member_span *members, int *member_count, char *err)
{
    gm_json_parser2 p;
    int count = 0;
    gm2_json_init(&p, buf, len);
    if (!gm2_json_expect(&p, '{')) {
        gm2_set_error(err, p.err);
        return 0;
    }
    gm2_json_skip_ws(&p);
    if (gm2_json_peek(&p) == '}') {
        p.pos++;
        *member_count = 0;
        return 1;
    }
    while (!gm2_json_eof(&p)) {
        char key[GMYY_NAME_CAP];
        long start;
        long end;
        gm2_json_skip_ws(&p);
        if (gm2_json_peek(&p) == '}') break;
        start = p.pos;
        if (!gm2_json_parse_string(&p, key, sizeof(key))) {
            gm2_set_error(err, p.err);
            return 0;
        }
        if (!gm2_json_expect(&p, ':')) {
            gm2_set_error(err, p.err);
            return 0;
        }
        if (!gm2_json_skip_value(&p)) {
            gm2_set_error(err, p.err);
            return 0;
        }
        end = p.pos;
        if (count >= GMYY_ROOT_MEMBER_CAP) {
            gm2_set_error(err, "too many root members for fixed buffer");
            return 0;
        }
        gm2_copy_str(members[count].key, (int)sizeof(members[count].key), key);
        members[count].start = start;
        members[count].end = end;
        count++;
        gm2_json_skip_ws(&p);
        if (gm2_json_peek(&p) == ',') {
            p.pos++;
            gm2_json_skip_ws(&p);
            if (gm2_json_peek(&p) == '}') {
                p.pos++;
                break;
            }
            continue;
        }
        if (gm2_json_peek(&p) == '}') {
            p.pos++;
            break;
        }
        gm2_format(err, "bad root object near byte %ld", p.pos);
        return 0;
    }
    *member_count = count;
    return 1;
}

static void gm2_write_trimmed_span(FILE *out, const char *buf, long start, long end)
{
    while (start < end && (buf[start] == ' ' || buf[start] == '\t' || buf[start] == '\r' || buf[start] == '\n')) start++;
    while (end > start && (buf[end - 1] == ' ' || buf[end - 1] == '\t' || buf[end - 1] == '\r' || buf[end - 1] == '\n')) end--;
    fwrite(buf + start, 1, (size_t)(end - start), out);
}

static int gm2_rewrite_root(FILE *out, const char *buf, long len, const gm_room_meta2 *m, const int *order, int order_count, char *err)
{
    gm_root_member_span members[GMYY_ROOT_MEMBER_CAP];
    int member_count;
    int i;
    int first = 1;
    if (!gm2_collect_root_members(buf, len, members, &member_count, err)) return 0;
    fputs("{\n", out);
    for (i = 0; i < member_count; ++i) {
        if (gm2_streq(members[i].key, "instanceCreationOrder") || gm2_streq(members[i].key, "instanceCreationOrderIDs") || gm2_streq(members[i].key, "inheritCreationOrder")) {
            continue;
        }
        if (!first) fputs(",\n", out);
        fputs("  ", out);
        gm2_write_trimmed_span(out, buf, members[i].start, members[i].end);
        first = 0;
    }
    if (!first) fputs(",\n", out);
    fputs("  ", out);
    if (m->kind == GM_ORDER_KIND_IDS) gm2_write_json_string(out, "instanceCreationOrderIDs");
    else gm2_write_json_string(out, "instanceCreationOrder");
    fputs(": ", out);
    gm2_emit_creation_order(out, m, order, order_count);
    fputs(",\n  ", out);
    gm2_write_json_string(out, "inheritCreationOrder");
    fputs(": false\n}\n", out);
    (void)err;
    return 1;
}

static int gm2_write_audit_report(FILE *out, const char *room_file, const gm_room_meta2 *m, const int *order, int order_count)
{
    int i;
    char room_cc_resolved[GMYY_PATH_CAP * 2];
    fprintf(out, "room: %s\n", room_file);
    fprintf(out, "instances parsed/visual-order-count: %d / %d\n", m->instance_count, order_count);
    fprintf(out, "creation-order style emitted: %s\n", m->kind == GM_ORDER_KIND_IDS ? "instanceCreationOrderIDs" : "instanceCreationOrder");
    fprintf(out, "creation-order entries in source yy: %d\n", m->raw_order_count);
    fprintf(out, "stale source order entries dropped while repairing: %d\n", m->dropped_existing_entries);
    fprintf(out, "inheritCreationOrder in source: %s\n", m->has_inherit_creation_order ? (m->inherit_creation_order ? "true" : "false") : "<missing>");
    if (m->used_object_order_fallback) {
        fprintf(out, "fallback: switched to object-style instanceCreationOrder because one or more visual instances had no stable id for IDs-style emission\n");
    }
    if (m->has_room_creation_code_file) {
        if (m->room_creation_code_file_nonempty) {
            gm2_resolve_macro_path(room_file, m->room_creation_code_file, room_cc_resolved, (int)sizeof(room_cc_resolved));
            fprintf(out, "room creationCodeFile: %s\n", m->room_creation_code_file);
            fprintf(out, "room creationCodeFile resolved exists: %s\n", gm2_file_exists(room_cc_resolved) ? "yes" : "no");
        } else {
            fprintf(out, "room creationCodeFile: <empty>\n");
        }
    } else {
        fprintf(out, "room creationCodeFile: <missing>\n");
    }
    if (m->has_room_inherit_code) fprintf(out, "room inheritCode: %s\n", m->room_inherit_code ? "true" : "false");
    else fprintf(out, "room inheritCode: <missing>\n");
    fprintf(out, "room path used in instanceCreationOrder objects: %s\n", (m->kind == GM_ORDER_KIND_IDS) ? "<n/a>" : (m->room_path[0] ? m->room_path : "<unknown>"));
    fprintf(out, "\ncreation order after sync:\n");
    for (i = 0; i < order_count; ++i) {
        int idx = order[i];
        fprintf(out, "  %d. %s\n", i + 1, m->instances[idx].name);
    }
    fprintf(out, "\ninstance metadata audit (heuristic):\n");
    for (i = 0; i < m->instance_count; ++i) {
        const gm_instance_meta2 *inst = &m->instances[i];
        char resolved[GMYY_PATH_CAP * 2];
        fprintf(out, "- %s\n", inst->name);
        fprintf(out, "  visual-index: %d\n", inst->visual_order_index);
        fprintf(out, "  raw-id: %s\n", inst->id[0] ? inst->id : "<missing>");
        fprintf(out, "  creation-meta: %s\n", inst->has_creation_key ? "present" : "none detected");
        if (inst->has_creation_code_file) {
            fprintf(out, "  creationCodeFile: %s\n", inst->creation_code_file_nonempty ? inst->creation_code_file : "<empty>");
            if (inst->creation_code_file_nonempty) {
                gm2_resolve_macro_path(room_file, inst->creation_code_file, resolved, (int)sizeof(resolved));
                fprintf(out, "  creationCodeFile exists: %s\n", gm2_file_exists(resolved) ? "yes" : "no");
            }
        } else if (inst->has_has_creation_code) {
            char room_dir[GMYY_PATH_CAP];
            char guess[GMYY_PATH_CAP * 2];
            gm2_room_dir_from_room_path(room_file, room_dir, (int)sizeof(room_dir));
            sprintf(guess, "InstanceCreationCode_%s.gml", inst->name);
            gm2_join_path(resolved, (int)sizeof(resolved), room_dir, guess);
            fprintf(out, "  hasCreationCode flag: present\n");
            fprintf(out, "  guessed instance creation code file exists: %s\n", gm2_file_exists(resolved) ? "yes" : "no");
        }
        fprintf(out, "  pre-meta: %s\n", inst->has_pre_key ? "present" : "none detected");
        if (inst->has_properties_array) fprintf(out, "  properties[]: %s\n", inst->properties_nonempty ? "non-empty" : "empty");
        if (inst->has_property_overrides) fprintf(out, "  propertyOverrides[]: %s\n", inst->property_overrides_nonempty ? "non-empty" : "empty");
        if (!inst->has_creation_key && !inst->has_pre_key) {
            fprintf(out, "  note: no creation/pre-creation metadata markers were seen for this instance\n");
        }
    }
    return 1;
}

static int gm2_sync_room_file(const char *input_path, const char *patch_path, const char *output_path, const char *report_path, char *err)
{
    static char raw_buf[GMYY_FILE_CAP];
    static gm_room_parser parser;
    static gm_room room;
    static gm_patch_set patches;
    static gm_room_meta2 meta;
    static int order[GMYY_MAX_INSTANCES];
    gm_json_parser2 jp;
    int order_count;
    long len;
    FILE *out;
    FILE *report = NULL;
    char tmp1[L_tmpnam + 32];

    gm_parser_zero(&parser);
    gm_patch_set_zero(&patches);

    if (patch_path != NULL && patch_path[0] != '\0') {
        tmpnam(tmp1);
        if (!gm_room_patch_file(input_path, patch_path, tmp1, &parser, &patches, &room)) {
            gm2_set_error(err, gm_patch_last_error(&patches));
            if (err[0] == '\0') gm2_set_error(err, gm_room_last_error(&parser));
            remove(tmp1);
            return 0;
        }
    } else {
        tmpnam(tmp1);
        {
            FILE *src = fopen(input_path, "rb");
            FILE *dst;
            int ch;
            if (src == NULL) {
                gm2_set_error(err, "could not open input room file");
                return 0;
            }
            dst = fopen(tmp1, "wb");
            if (dst == NULL) {
                fclose(src);
                gm2_set_error(err, "could not open temp file");
                return 0;
            }
            while ((ch = fgetc(src)) != EOF) fputc(ch, dst);
            fclose(src);
            fclose(dst);
        }
    }

    gm_parser_zero(&parser);
    if (!gm_room_load_file(&parser, tmp1, &room)) {
        gm2_set_error(err, gm_room_last_error(&parser));
        remove(tmp1);
        return 0;
    }

    len = gm2_read_file(tmp1, raw_buf, GMYY_FILE_CAP, err);
    if (len < 0) {
        remove(tmp1);
        return 0;
    }
    gm2_json_init(&jp, raw_buf, len);
    if (!gm2_parse_room_meta(&jp, &meta, err)) {
        remove(tmp1);
        return 0;
    }
    gm2_meta_resolve_kind_and_path(&meta, output_path);
    gm2_meta_build_existing_order(&meta);
    if (!gm2_build_visual_order(&meta, order, &order_count, err)) {
        remove(tmp1);
        return 0;
    }

    out = fopen(output_path, "wb");
    if (out == NULL) {
        gm2_set_error(err, "could not open output file for writing");
        remove(tmp1);
        return 0;
    }
    if (!gm2_rewrite_root(out, raw_buf, len, &meta, order, order_count, err)) {
        fclose(out);
        remove(output_path);
        remove(tmp1);
        return 0;
    }
    fclose(out);

    if (report_path != NULL && report_path[0] != '\0') {
        report = fopen(report_path, "wb");
        if (report == NULL) {
            remove(tmp1);
            gm2_set_error(err, "could not open report output file");
            return 0;
        }
        gm2_write_audit_report(report, output_path, &meta, order, order_count);
        fclose(report);
    }

    remove(tmp1);
    return 1;
}

static int gm2_audit_only(const char *input_path, const char *report_path, char *err)
{
    static char raw_buf[GMYY_FILE_CAP];
    static gm_room_meta2 meta;
    static int order[GMYY_MAX_INSTANCES];
    gm_json_parser2 jp;
    int order_count;
    long len;
    FILE *out;

    len = gm2_read_file(input_path, raw_buf, GMYY_FILE_CAP, err);
    if (len < 0) return 0;
    gm2_json_init(&jp, raw_buf, len);
    if (!gm2_parse_room_meta(&jp, &meta, err)) return 0;
    gm2_meta_resolve_kind_and_path(&meta, input_path);
    gm2_meta_build_existing_order(&meta);
    if (!gm2_build_visual_order(&meta, order, &order_count, err)) return 0;

    if (report_path != NULL && report_path[0] != '\0') {
        out = fopen(report_path, "wb");
        if (out == NULL) {
            gm2_set_error(err, "could not open audit report output file");
            return 0;
        }
        gm2_write_audit_report(out, input_path, &meta, order, order_count);
        fclose(out);
    } else {
        gm2_write_audit_report(stdout, input_path, &meta, order, order_count);
    }
    return 1;
}

static void gm2_usage(FILE *out)
{
    fputs("gm_room_yy_combined_sync\n\n", out);
    fputs("Usage:\n", out);
    fputs("  gm_room_yy_combined_sync patch <input_room.yy> <visual_patch.gmp> <output_room.yy> [report.txt]\n", out);
    fputs("  gm_room_yy_combined_sync sync  <input_room.yy> <output_room.yy> [report.txt]\n", out);
    fputs("  gm_room_yy_combined_sync audit <room.yy> [report.txt]\n\n", out);
    fputs("What it does:\n", out);
    fputs("  - applies visual/structural instance+layer patches using the order patcher\n", out);
    fputs("  - rebuilds instanceCreationOrder from final visual order\n", out);
    fputs("  - forces inheritCreationOrder to false in the output room\n", out);
    fputs("  - emits a heuristic metadata audit for room creation code, instance creation code,\n", out);
    fputs("    and pre-creation markers such as properties/propertyOverrides\n", out);
}

int main(int argc, char **argv)
{
    char err[GMYY_ERR_CAP];
    err[0] = '\0';
    if (argc < 2) {
        gm2_usage(stderr);
        return 1;
    }
    if (gm2_streq(argv[1], "patch")) {
        if (argc < 5 || argc > 6) {
            gm2_usage(stderr);
            return 1;
        }
        if (!gm2_sync_room_file(argv[2], argv[3], argv[4], argc >= 6 ? argv[5] : NULL, err)) {
            fprintf(stderr, "error: %s\n", err[0] ? err : "unknown error");
            return 1;
        }
        return 0;
    }
    if (gm2_streq(argv[1], "sync")) {
        if (argc < 4 || argc > 5) {
            gm2_usage(stderr);
            return 1;
        }
        if (!gm2_sync_room_file(argv[2], NULL, argv[3], argc >= 5 ? argv[4] : NULL, err)) {
            fprintf(stderr, "error: %s\n", err[0] ? err : "unknown error");
            return 1;
        }
        return 0;
    }
    if (gm2_streq(argv[1], "audit")) {
        if (argc < 3 || argc > 4) {
            gm2_usage(stderr);
            return 1;
        }
        if (!gm2_audit_only(argv[2], argc >= 4 ? argv[3] : NULL, err)) {
            fprintf(stderr, "error: %s\n", err[0] ? err : "unknown error");
            return 1;
        }
        return 0;
    }
    gm2_usage(stderr);
    return 1;
}
