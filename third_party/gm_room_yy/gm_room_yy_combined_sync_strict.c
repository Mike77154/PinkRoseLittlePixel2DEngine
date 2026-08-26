#define main gm_room_yy_combined_sync__base_main
#include "gm_room_yy_combined_sync.c"
#undef main

#ifndef GM3_ROOM_PATHS_CAP
#define GM3_ROOM_PATHS_CAP 512
#endif

#ifndef GM3_SCAN_BUF_CAP
#define GM3_SCAN_BUF_CAP 4096
#endif

typedef struct gm3_validation_summary {
    int rooms_checked;
    int instances_checked;
    int files_checked;
    int warnings;
    int errors;
    int missing_files;
    int unreadable_files;
    int non_gml_extension;
    int binary_like_files;
    int stale_creation_order_repairs;
    int duplicate_instance_names;
    int relative_path_move_risks;
    int implicit_precreation_markers;
} gm3_validation_summary;

static void gm3_summary_zero(gm3_validation_summary *s)
{
    memset(s, 0, sizeof(*s));
}

static int gm3_tolower_ascii(int c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A' + 'a';
    return c;
}

static int gm3_streq_ci(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (gm3_tolower_ascii((unsigned char)*a) != gm3_tolower_ascii((unsigned char)*b)) return 0;
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

static int gm3_has_gml_extension(const char *path)
{
    const char *dot = strrchr(path, '.');
    if (dot == NULL) return 0;
    return gm3_streq_ci(dot, ".gml");
}

static int gm3_file_readable(const char *path)
{
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) return 0;
    fclose(fp);
    return 1;
}

static int gm3_file_looks_text(const char *path)
{
    FILE *fp;
    unsigned char buf[GM3_SCAN_BUF_CAP];
    size_t nread;
    size_t i;
    fp = fopen(path, "rb");
    if (fp == NULL) return 0;
    nread = fread(buf, 1, sizeof(buf), fp);
    fclose(fp);
    for (i = 0; i < nread; ++i) {
        if (buf[i] == 0) return 0;
    }
    return 1;
}

static int gm3_starts_with(const char *s, const char *prefix)
{
    while (*prefix != '\0') {
        if (*s != *prefix) return 0;
        ++s;
        ++prefix;
    }
    return 1;
}

static int gm3_ends_with_ci(const char *s, const char *suffix)
{
    size_t slen = strlen(s);
    size_t tlen = strlen(suffix);
    if (tlen > slen) return 0;
    return gm3_streq_ci(s + (slen - tlen), suffix);
}

static void gm3_normalize_slashes_copy(char *dst, int cap, const char *src)
{
    int i;
    if (cap <= 0) return;
    for (i = 0; src[i] != '\0' && i < cap - 1; ++i) {
        dst[i] = (src[i] == '\\') ? '/' : src[i];
    }
    dst[i] = '\0';
}

static int gm3_is_room_yy_path_string(const char *s)
{
    char norm[GMYY_PATH_CAP * 2];
    gm3_normalize_slashes_copy(norm, (int)sizeof(norm), s);
    if (!gm3_ends_with_ci(norm, ".yy")) return 0;
    if (gm3_starts_with(norm, "rooms/")) return 1;
    if (strstr(norm, "/rooms/") != NULL) return 1;
    return 0;
}

static int gm3_add_unique_room_path(char paths[][GMYY_PATH_CAP], int *count, const char *s)
{
    int i;
    char norm[GMYY_PATH_CAP];
    const char *start;
    gm3_normalize_slashes_copy(norm, (int)sizeof(norm), s);
    start = strstr(norm, "/rooms/");
    if (start != NULL) start++;
    else if (gm3_starts_with(norm, "rooms/")) start = norm;
    else return 1;
    for (i = 0; i < *count; ++i) {
        if (strcmp(paths[i], start) == 0) return 1;
    }
    if (*count >= GM3_ROOM_PATHS_CAP) return 0;
    gm2_copy_str(paths[*count], GMYY_PATH_CAP, start);
    (*count)++;
    return 1;
}

static int gm3_collect_room_paths_from_json_strings(const char *buf, long len, char paths[][GMYY_PATH_CAP], int *count, char *err)
{
    gm_json_parser2 p;
    char tmp[GMYY_PATH_CAP * 2];
    gm2_json_init(&p, buf, len);
    *count = 0;
    while (!gm2_json_eof(&p)) {
        if (gm2_json_peek(&p) == '"') {
            if (!gm2_json_parse_string(&p, tmp, (int)sizeof(tmp))) {
                gm2_set_error(err, p.err);
                return 0;
            }
            if (gm3_is_room_yy_path_string(tmp)) {
                if (!gm3_add_unique_room_path(paths, count, tmp)) {
                    gm2_set_error(err, "too many room paths collected from project file");
                    return 0;
                }
            }
        } else {
            p.pos++;
        }
    }
    return 1;
}

static void gm3_append_issue(FILE *out, gm3_validation_summary *sum, int is_error, const char *scope, const char *name, const char *msg)
{
    if (out == NULL) return;
    fprintf(out, "  [%s] %s", is_error ? "error" : "warn", scope);
    if (name != NULL && name[0] != '\0') fprintf(out, " %s", name);
    fprintf(out, ": %s\n", msg);
    if (sum != NULL) {
        if (is_error) sum->errors++;
        else sum->warnings++;
    }
}

static int gm3_instance_guess_creation_code_path(const char *room_file, const gm_instance_meta2 *inst, char *out, int cap)
{
    char room_dir[GMYY_PATH_CAP];
    char guess[GMYY_PATH_CAP * 2];
    if (!inst->has_has_creation_code) return 0;
    gm2_room_dir_from_room_path(room_file, room_dir, (int)sizeof(room_dir));
    sprintf(guess, "InstanceCreationCode_%s.gml", inst->name);
    gm2_join_path(out, cap, room_dir, guess);
    return 1;
}

static void gm3_dirname_copy(const char *path, char *out, int cap)
{
    gm2_room_dir_from_room_path(path, out, cap);
}

static int gm3_same_dir(const char *a, const char *b)
{
    char da[GMYY_PATH_CAP * 2];
    char db[GMYY_PATH_CAP * 2];
    gm3_dirname_copy(a, da, (int)sizeof(da));
    gm3_dirname_copy(b, db, (int)sizeof(db));
    gm3_normalize_slashes_copy(da, (int)sizeof(da), da);
    gm3_normalize_slashes_copy(db, (int)sizeof(db), db);
    return strcmp(da, db) == 0;
}

static int gm3_is_relative_non_project_path(const char *p)
{
    if (p == NULL || p[0] == '\0') return 0;
    if (strncmp(p, "${project_dir}/", 15) == 0) return 0;
    if (p[0] == '/' || (isalpha((unsigned char)p[0]) && p[1] == ':')) return 0;
    return 1;
}

static int gm3_validate_gml_ref(FILE *out, gm3_validation_summary *sum, int strict, const char *scope, const char *name, const char *logical_path, const char *resolved_path)
{
    char msg[GMYY_ERR_CAP * 2];
    int errors_before = sum->errors;

    if (!gm3_has_gml_extension(logical_path)) {
        sprintf(msg, "reference does not end with .gml -> %s", logical_path);
        gm3_append_issue(out, sum, strict, scope, name, msg);
        sum->non_gml_extension++;
    }

    sum->files_checked++;
    if (!gm2_file_exists(resolved_path)) {
        sprintf(msg, "referenced file missing -> %s", resolved_path);
        gm3_append_issue(out, sum, strict, scope, name, msg);
        sum->missing_files++;
        return errors_before == sum->errors;
    }
    if (!gm3_file_readable(resolved_path)) {
        sprintf(msg, "referenced file exists but could not be opened -> %s", resolved_path);
        gm3_append_issue(out, sum, strict, scope, name, msg);
        sum->unreadable_files++;
        return errors_before == sum->errors;
    }
    if (!gm3_file_looks_text(resolved_path)) {
        sprintf(msg, "referenced file looks binary or contains NUL bytes -> %s", resolved_path);
        gm3_append_issue(out, sum, strict, scope, name, msg);
        sum->binary_like_files++;
    }

    return errors_before == sum->errors;
}

static void gm3_validate_duplicate_names(FILE *out, gm3_validation_summary *sum, int strict, const gm_room_meta2 *m)
{
    int i;
    int j;
    char msg[GMYY_ERR_CAP * 2];
    for (i = 0; i < m->instance_count; ++i) {
        for (j = i + 1; j < m->instance_count; ++j) {
            if (m->instances[i].name[0] != '\0' && strcmp(m->instances[i].name, m->instances[j].name) == 0) {
                sprintf(msg, "duplicate instance name also used by visual instance index %d", m->instances[j].visual_order_index);
                gm3_append_issue(out, sum, strict, "instance", m->instances[i].name, msg);
                sum->duplicate_instance_names++;
            }
        }
    }
}

static int gm3_validate_loaded_room(FILE *out, const char *room_file, const gm_room_meta2 *m, const int *order, int order_count, int strict, gm3_validation_summary *sum, char *err)
{
    int i;
    int errors_before;
    char resolved[GMYY_PATH_CAP * 2];
    char guessed[GMYY_PATH_CAP * 2];
    char msg[GMYY_ERR_CAP * 2];
    (void)order;
    (void)order_count;
    (void)err;

    if (sum != NULL) {
        sum->rooms_checked++;
        sum->instances_checked += m->instance_count;
    }
    errors_before = (sum != NULL) ? sum->errors : 0;

    if (out != NULL) {
        fputs("\nstrict filesystem/meta validation:\n", out);
    }

    if (m->dropped_existing_entries > 0) {
        sprintf(msg, "source creation order had %d stale or dangling entries repaired during sync", m->dropped_existing_entries);
        gm3_append_issue(out, sum, 0, "room", "creation-order", msg);
        if (sum != NULL) sum->stale_creation_order_repairs += m->dropped_existing_entries;
    }
    if (m->used_object_order_fallback) {
        gm3_append_issue(out, sum, 0, "room", "creation-order", "switched from IDs-style emission to object-style emission because one or more visual instances had no stable id");
    }

    gm3_validate_duplicate_names(out, sum, strict, m);

    if (m->has_room_creation_code_file && m->room_creation_code_file_nonempty) {
        gm2_resolve_macro_path(room_file, m->room_creation_code_file, resolved, (int)sizeof(resolved));
        gm3_validate_gml_ref(out, sum, strict, "room", "creationCodeFile", m->room_creation_code_file, resolved);
    }

    for (i = 0; i < m->instance_count; ++i) {
        const gm_instance_meta2 *inst = &m->instances[i];
        int has_file_ref = 0;
        if (inst->has_creation_code_file && inst->creation_code_file_nonempty) {
            gm2_resolve_macro_path(room_file, inst->creation_code_file, resolved, (int)sizeof(resolved));
            gm3_validate_gml_ref(out, sum, strict, "instance", inst->name, inst->creation_code_file, resolved);
            has_file_ref = 1;
            if (inst->has_has_creation_code && gm3_instance_guess_creation_code_path(room_file, inst, guessed, (int)sizeof(guessed))) {
                if (strcmp(resolved, guessed) != 0) {
                    gm3_append_issue(out, sum, 0, "instance", inst->name, "creationCodeFile path and hasCreationCode convention resolve to different files");
                }
            }
        }
        if (inst->has_has_creation_code && !has_file_ref) {
            if (gm3_instance_guess_creation_code_path(room_file, inst, guessed, (int)sizeof(guessed))) {
                sprintf(resolved, "InstanceCreationCode_%s.gml", inst->name);
                gm3_validate_gml_ref(out, sum, strict, "instance", inst->name, resolved, guessed);
            }
        }
        if (inst->properties_nonempty || inst->property_overrides_nonempty) {
            if (sum != NULL) sum->implicit_precreation_markers++;
            gm3_append_issue(out, sum, 0, "instance", inst->name, "non-empty properties/propertyOverrides metadata implies pre-creation state from variable overrides");
        }
        if (inst->has_pre_key && !inst->properties_nonempty && !inst->property_overrides_nonempty) {
            gm3_append_issue(out, sum, 0, "instance", inst->name, "preCreationCode/pre_creation_code field present without non-empty variable override arrays");
        }
    }

    return (sum == NULL) ? 1 : (strict ? (sum->errors == errors_before) : 1);
}

static int gm3_load_meta_and_order(const char *room_file, gm_room_meta2 *meta, int *order, int *order_count, char *err)
{
    static char raw_buf[GMYY_FILE_CAP];
    gm_json_parser2 jp;
    long len;

    len = gm2_read_file(room_file, raw_buf, GMYY_FILE_CAP, err);
    if (len < 0) return 0;
    gm2_json_init(&jp, raw_buf, len);
    if (!gm2_parse_room_meta(&jp, meta, err)) return 0;
    gm2_meta_resolve_kind_and_path(meta, room_file);
    gm2_meta_build_existing_order(meta);
    if (!gm2_build_visual_order(meta, order, order_count, err)) return 0;
    return 1;
}

static int gm3_append_single_room_report(const char *room_file, const char *report_path, int strict, gm3_validation_summary *sum, char *err)
{
    static gm_room_meta2 meta;
    static int order[GMYY_MAX_INSTANCES];
    int order_count;
    FILE *out;
    int ok;

    if (!gm3_load_meta_and_order(room_file, &meta, order, &order_count, err)) return 0;

    out = (report_path != NULL && report_path[0] != '\0') ? fopen(report_path, "ab") : stdout;
    if (out == NULL) {
        gm2_set_error(err, "could not open report file for append");
        return 0;
    }

    if (report_path != NULL && report_path[0] != '\0') {
        fprintf(out, "============================================================\n");
    }
    gm2_write_audit_report(out, room_file, &meta, order, order_count);
    ok = gm3_validate_loaded_room(out, room_file, &meta, order, order_count, strict, sum, err);
    if (report_path != NULL && report_path[0] != '\0') {
        fprintf(out, "\n");
        fclose(out);
    }
    return ok;
}

static int gm3_append_move_risk_report(FILE *out, gm3_validation_summary *sum, const char *input_room, const char *output_room, const gm_room_meta2 *meta)
{
    int i;
    int risk_found = 0;
    if (gm3_same_dir(input_room, output_room)) return 1;
    if (meta->has_room_creation_code_file && gm3_is_relative_non_project_path(meta->room_creation_code_file)) {
        gm3_append_issue(out, sum, 0, "room", "creationCodeFile", "output room is being written to a different directory; relative room creationCodeFile may no longer resolve the same way");
        sum->relative_path_move_risks++;
        risk_found = 1;
    }
    for (i = 0; i < meta->instance_count; ++i) {
        const gm_instance_meta2 *inst = &meta->instances[i];
        if (inst->has_creation_code_file && inst->creation_code_file_nonempty && gm3_is_relative_non_project_path(inst->creation_code_file)) {
            gm3_append_issue(out, sum, 0, "instance", inst->name, "output room is being written to a different directory; relative instance creationCodeFile may no longer resolve the same way");
            sum->relative_path_move_risks++;
            risk_found = 1;
        }
    }
    return !risk_found;
}


static int gm3_fix_output_room_path_if_needed(const char *output_path, char *err)
{
    static char raw_buf[GMYY_FILE_CAP];
    static gm_room_meta2 meta;
    static int order[GMYY_MAX_INSTANCES];
    gm_json_parser2 jp;
    long len;
    int order_count;
    char expected[GMYY_PATH_CAP];
    FILE *out;

    len = gm2_read_file(output_path, raw_buf, GMYY_FILE_CAP, err);
    if (len < 0) return 0;
    gm2_json_init(&jp, raw_buf, len);
    if (!gm2_parse_room_meta(&jp, &meta, err)) return 0;
    gm2_meta_resolve_kind_and_path(&meta, output_path);
    gm2_meta_build_existing_order(&meta);
    if (!gm2_build_visual_order(&meta, order, &order_count, err)) return 0;
    if (meta.kind != GM_ORDER_KIND_OBJECTS) return 1;
    gm2_guess_room_path(output_path, expected, (int)sizeof(expected));
    if (strcmp(meta.room_path, expected) == 0) return 1;
    gm2_copy_str(meta.room_path, (int)sizeof(meta.room_path), expected);
    out = fopen(output_path, "wb");
    if (out == NULL) {
        gm2_set_error(err, "could not reopen output file to refresh instanceCreationOrder room path");
        return 0;
    }
    if (!gm2_rewrite_root(out, raw_buf, len, &meta, order, order_count, err)) {
        fclose(out);
        return 0;
    }
    fclose(out);
    return 1;
}

static int gm3_sync_or_patch_strict(const char *input_path, const char *patch_path, const char *output_path, const char *report_path, int strict, char *err)
{
    gm3_validation_summary sum;
    int ok;

    gm3_summary_zero(&sum);
    if (!gm2_sync_room_file(input_path, patch_path, output_path, NULL, err)) return 0;
    if (!gm3_fix_output_room_path_if_needed(output_path, err)) {
        remove(output_path);
        return 0;
    }

    if (report_path != NULL && report_path[0] != '\0') {
        FILE *clear = fopen(report_path, "wb");
        if (clear == NULL) {
            remove(output_path);
            gm2_set_error(err, "could not open report file for writing");
            return 0;
        }
        fclose(clear);
    }

    if (!gm3_append_single_room_report(output_path, report_path, strict, &sum, err)) {
        if (strict) remove(output_path);
        return 0;
    }

    {
        static gm_room_meta2 meta;
        static int order[GMYY_MAX_INSTANCES];
        int order_count;
        if (!gm3_load_meta_and_order(output_path, &meta, order, &order_count, err)) {
            if (strict) remove(output_path);
            return 0;
        }
        if (report_path != NULL && report_path[0] != '\0') {
            FILE *app = fopen(report_path, "ab");
            if (app == NULL) {
                if (strict) remove(output_path);
                gm2_set_error(err, "could not open report file for move-risk append");
                return 0;
            }
            gm3_append_move_risk_report(app, &sum, input_path, output_path, &meta);
            fprintf(app, "summary: rooms=%d instances=%d files=%d warnings=%d errors=%d missing=%d unreadable=%d binary_like=%d\n",
                sum.rooms_checked, sum.instances_checked, sum.files_checked,
                sum.warnings, sum.errors, sum.missing_files, sum.unreadable_files, sum.binary_like_files);
            fclose(app);
        } else {
            gm3_append_move_risk_report(stdout, &sum, input_path, output_path, &meta);
            fprintf(stdout, "summary: rooms=%d instances=%d files=%d warnings=%d errors=%d missing=%d unreadable=%d binary_like=%d\n",
                sum.rooms_checked, sum.instances_checked, sum.files_checked,
                sum.warnings, sum.errors, sum.missing_files, sum.unreadable_files, sum.binary_like_files);
        }
    }

    ok = (!strict || sum.errors == 0);
    if (!ok) {
        remove(output_path);
        gm2_set_error(err, "strict validation failed after sync; output file removed");
        return 0;
    }
    return 1;
}

static int gm3_audit_single_room(const char *room_file, const char *report_path, int strict, char *err)
{
    gm3_validation_summary sum;
    int ok;
    gm3_summary_zero(&sum);

    if (report_path != NULL && report_path[0] != '\0') {
        FILE *clear = fopen(report_path, "wb");
        if (clear == NULL) {
            gm2_set_error(err, "could not open report file for writing");
            return 0;
        }
        fclose(clear);
    }

    ok = gm3_append_single_room_report(room_file, report_path, strict, &sum, err);
    if (!ok) return 0;

    if (report_path != NULL && report_path[0] != '\0') {
        FILE *out = fopen(report_path, "ab");
        if (out == NULL) {
            gm2_set_error(err, "could not append summary to report file");
            return 0;
        }
        fprintf(out, "summary: rooms=%d instances=%d files=%d warnings=%d errors=%d missing=%d unreadable=%d binary_like=%d\n",
            sum.rooms_checked, sum.instances_checked, sum.files_checked,
            sum.warnings, sum.errors, sum.missing_files, sum.unreadable_files, sum.binary_like_files);
        fclose(out);
    } else {
        fprintf(stdout, "summary: rooms=%d instances=%d files=%d warnings=%d errors=%d missing=%d unreadable=%d binary_like=%d\n",
            sum.rooms_checked, sum.instances_checked, sum.files_checked,
            sum.warnings, sum.errors, sum.missing_files, sum.unreadable_files, sum.binary_like_files);
    }

    if (strict && sum.errors > 0) {
        gm2_set_error(err, "strict audit failed");
        return 0;
    }
    return 1;
}

static int gm3_project_audit(const char *project_yyp, const char *report_path, int strict, char *err)
{
    static char yyp_buf[GMYY_FILE_CAP];
    char room_paths[GM3_ROOM_PATHS_CAP][GMYY_PATH_CAP];
    char yyp_dir[GMYY_PATH_CAP * 2];
    gm3_validation_summary total;
    long len;
    int room_count;
    int i;
    FILE *out = NULL;

    gm3_summary_zero(&total);
    if (report_path != NULL && report_path[0] != '\0') {
        out = fopen(report_path, "wb");
        if (out == NULL) {
            gm2_set_error(err, "could not open project audit report file");
            return 0;
        }
        fprintf(out, "project: %s\n\n", project_yyp);
        fclose(out);
    }

    len = gm2_read_file(project_yyp, yyp_buf, GMYY_FILE_CAP, err);
    if (len < 0) return 0;
    if (!gm3_collect_room_paths_from_json_strings(yyp_buf, len, room_paths, &room_count, err)) return 0;
    gm2_room_dir_from_room_path(project_yyp, yyp_dir, (int)sizeof(yyp_dir));

    if (room_count <= 0) {
        gm2_set_error(err, "no room .yy paths were discovered in the project file");
        return 0;
    }

    for (i = 0; i < room_count; ++i) {
        char abs_room[GMYY_PATH_CAP * 2];
        gm3_validation_summary one;
        gm3_summary_zero(&one);
        gm2_join_path(abs_room, (int)sizeof(abs_room), yyp_dir, room_paths[i]);
        if (!gm3_append_single_room_report(abs_room, report_path, strict, &one, err)) {
            total.rooms_checked += one.rooms_checked;
            total.instances_checked += one.instances_checked;
            total.files_checked += one.files_checked;
            total.warnings += one.warnings;
            total.errors += one.errors;
            total.missing_files += one.missing_files;
            total.unreadable_files += one.unreadable_files;
            total.non_gml_extension += one.non_gml_extension;
            total.binary_like_files += one.binary_like_files;
            total.stale_creation_order_repairs += one.stale_creation_order_repairs;
            total.duplicate_instance_names += one.duplicate_instance_names;
            total.relative_path_move_risks += one.relative_path_move_risks;
            total.implicit_precreation_markers += one.implicit_precreation_markers;
            return 0;
        }
        total.rooms_checked += one.rooms_checked;
        total.instances_checked += one.instances_checked;
        total.files_checked += one.files_checked;
        total.warnings += one.warnings;
        total.errors += one.errors;
        total.missing_files += one.missing_files;
        total.unreadable_files += one.unreadable_files;
        total.non_gml_extension += one.non_gml_extension;
        total.binary_like_files += one.binary_like_files;
        total.stale_creation_order_repairs += one.stale_creation_order_repairs;
        total.duplicate_instance_names += one.duplicate_instance_names;
        total.relative_path_move_risks += one.relative_path_move_risks;
        total.implicit_precreation_markers += one.implicit_precreation_markers;
    }

    if (report_path != NULL && report_path[0] != '\0') {
        out = fopen(report_path, "ab");
        if (out == NULL) {
            gm2_set_error(err, "could not append project summary");
            return 0;
        }
        fprintf(out, "project summary: rooms=%d instances=%d files=%d warnings=%d errors=%d missing=%d unreadable=%d binary_like=%d duplicate_names=%d stale_order_repairs=%d implicit_precreation_markers=%d\n",
            total.rooms_checked, total.instances_checked, total.files_checked,
            total.warnings, total.errors, total.missing_files, total.unreadable_files,
            total.binary_like_files, total.duplicate_instance_names,
            total.stale_creation_order_repairs, total.implicit_precreation_markers);
        fclose(out);
    } else {
        fprintf(stdout, "project summary: rooms=%d instances=%d files=%d warnings=%d errors=%d missing=%d unreadable=%d binary_like=%d duplicate_names=%d stale_order_repairs=%d implicit_precreation_markers=%d\n",
            total.rooms_checked, total.instances_checked, total.files_checked,
            total.warnings, total.errors, total.missing_files, total.unreadable_files,
            total.binary_like_files, total.duplicate_instance_names,
            total.stale_creation_order_repairs, total.implicit_precreation_markers);
    }

    if (strict && total.errors > 0) {
        gm2_set_error(err, "strict project audit failed");
        return 0;
    }
    return 1;
}

static void gm3_print_usage(FILE *out)
{
    fputs("gm_room_yy_combined_sync_strict\n\n", out);
    fputs("Base commands (delegated to the previous combined sync):\n", out);
    fputs("  patch <input_room.yy> <visual_patch.gmp> <output_room.yy> [report.txt]\n", out);
    fputs("  sync  <input_room.yy> <output_room.yy> [report.txt]\n", out);
    fputs("  audit <room.yy> [report.txt]\n\n", out);
    fputs("Strict / project commands:\n", out);
    fputs("  patch-strict <input_room.yy> <visual_patch.gmp> <output_room.yy> [report.txt]\n", out);
    fputs("  sync-strict  <input_room.yy> <output_room.yy> [report.txt]\n", out);
    fputs("  audit-strict <room.yy> [report.txt]\n", out);
    fputs("  project-audit <project.yyp> [report.txt]\n", out);
    fputs("  project-audit-strict <project.yyp> [report.txt]\n\n", out);
    fputs("Strict mode keeps the old sync/audit behaviour, then additionally checks:\n", out);
    fputs("  - room creationCodeFile paths against the real filesystem\n", out);
    fputs("  - instance creation code files via creationCodeFile or hasCreationCode convention\n", out);
    fputs("  - obvious binary/NUL-byte accidents in referenced .gml files\n", out);
    fputs("  - metadata smells around stale creation order and implicit pre-creation overrides\n", out);
}

int main(int argc, char **argv)
{
    char err[GMYY_ERR_CAP];
    err[0] = '\0';

    if (argc < 2) {
        gm3_print_usage(stdout);
        return 0;
    }

    if (gm2_streq(argv[1], "patch-strict")) {
        if (argc < 5) {
            gm3_print_usage(stderr);
            return 1;
        }
        if (!gm3_sync_or_patch_strict(argv[2], argv[3], argv[4], argc >= 6 ? argv[5] : NULL, 1, err)) {
            fprintf(stderr, "error: %s\n", err[0] ? err : "patch-strict failed");
            return 1;
        }
        return 0;
    }

    if (gm2_streq(argv[1], "sync-strict")) {
        if (argc < 4) {
            gm3_print_usage(stderr);
            return 1;
        }
        if (!gm3_sync_or_patch_strict(argv[2], NULL, argv[3], argc >= 5 ? argv[4] : NULL, 1, err)) {
            fprintf(stderr, "error: %s\n", err[0] ? err : "sync-strict failed");
            return 1;
        }
        return 0;
    }

    if (gm2_streq(argv[1], "audit-strict")) {
        if (argc < 3) {
            gm3_print_usage(stderr);
            return 1;
        }
        if (!gm3_audit_single_room(argv[2], argc >= 4 ? argv[3] : NULL, 1, err)) {
            fprintf(stderr, "error: %s\n", err[0] ? err : "audit-strict failed");
            return 1;
        }
        return 0;
    }

    if (gm2_streq(argv[1], "project-audit")) {
        if (argc < 3) {
            gm3_print_usage(stderr);
            return 1;
        }
        if (!gm3_project_audit(argv[2], argc >= 4 ? argv[3] : NULL, 0, err)) {
            fprintf(stderr, "error: %s\n", err[0] ? err : "project-audit failed");
            return 1;
        }
        return 0;
    }

    if (gm2_streq(argv[1], "project-audit-strict")) {
        if (argc < 3) {
            gm3_print_usage(stderr);
            return 1;
        }
        if (!gm3_project_audit(argv[2], argc >= 4 ? argv[3] : NULL, 1, err)) {
            fprintf(stderr, "error: %s\n", err[0] ? err : "project-audit-strict failed");
            return 1;
        }
        return 0;
    }

    return gm_room_yy_combined_sync__base_main(argc, argv);
}
