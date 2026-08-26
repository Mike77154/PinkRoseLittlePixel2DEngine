#include "atln/atln_matrix.h"

#define ATLN_PI_FIXED ((ATLN_Fixed)205887L)
#define ATLN_TWO_PI_FIXED ((ATLN_Fixed)411775L)
#define ATLN_HALF_PI_FIXED ((ATLN_Fixed)102943L)

static ATLN_Fixed atln_mat_wrap_pi(ATLN_Fixed r)
{
    while (r > ATLN_PI_FIXED) {
        r = r - ATLN_TWO_PI_FIXED;
    }
    while (r < -ATLN_PI_FIXED) {
        r = r + ATLN_TWO_PI_FIXED;
    }
    return r;
}

static ATLN_Fixed atln_mat_sin_rad(ATLN_Fixed r)
{
    ATLN_Fixed x;
    ATLN_Fixed x2;
    ATLN_Fixed x3;
    ATLN_Fixed x5;
    ATLN_Fixed a;
    ATLN_Fixed b;
    x = atln_mat_wrap_pi(r);
    x2 = atln_fixed_mul(x, x);
    x3 = atln_fixed_mul(x2, x);
    x5 = atln_fixed_mul(x3, x2);
    a = atln_fixed_div(x3, atln_fixed_from_int(6));
    b = atln_fixed_div(x5, atln_fixed_from_int(120));
    return x - a + b;
}

static ATLN_Fixed atln_deg_to_rad(ATLN_Fixed deg)
{
    ATLN_Fixed r;
    r = atln_fixed_mul(deg, ATLN_PI_FIXED);
    r = atln_fixed_div(r, atln_fixed_from_int(180));
    return r;
}

ATLN_Fixed atln_matrix_sin_deg(ATLN_Fixed deg)
{
    return atln_mat_sin_rad(atln_deg_to_rad(deg));
}

ATLN_Fixed atln_matrix_cos_deg(ATLN_Fixed deg)
{
    return atln_mat_sin_rad(atln_deg_to_rad(deg) + ATLN_HALF_PI_FIXED);
}

void atln_mat4_identity(ATLN_Mat4 *out_m)
{
    int i;
    if (out_m == 0) return;
    i = 0;
    while (i < ATLN_MATRIX4_SIZE) {
        out_m->m[i] = 0;
        i = i + 1;
    }
    out_m->m[0] = ATLN_FIXED_ONE;
    out_m->m[5] = ATLN_FIXED_ONE;
    out_m->m[10] = ATLN_FIXED_ONE;
    out_m->m[15] = ATLN_FIXED_ONE;
}

void atln_mat4_copy(ATLN_Mat4 *out_m, const ATLN_Mat4 *in_m)
{
    int i;
    if (out_m == 0 || in_m == 0) return;
    i = 0;
    while (i < ATLN_MATRIX4_SIZE) {
        out_m->m[i] = in_m->m[i];
        i = i + 1;
    }
}

void atln_mat4_mul(ATLN_Mat4 *out_m, const ATLN_Mat4 *a, const ATLN_Mat4 *b)
{
    ATLN_Mat4 r;
    int row;
    int col;
    int k;
    ATLN_Fixed acc;
    if (out_m == 0 || a == 0 || b == 0) return;
    row = 0;
    while (row < 4) {
        col = 0;
        while (col < 4) {
            acc = 0;
            k = 0;
            while (k < 4) {
                acc = acc + atln_fixed_mul(a->m[row * 4 + k], b->m[k * 4 + col]);
                k = k + 1;
            }
            r.m[row * 4 + col] = acc;
            col = col + 1;
        }
        row = row + 1;
    }
    atln_mat4_copy(out_m, &r);
}

void atln_mat4_offset(ATLN_Mat4 *out_m, ATLN_Fixed x, ATLN_Fixed y, ATLN_Fixed z)
{
    atln_mat4_identity(out_m);
    if (out_m == 0) return;
    out_m->m[3] = x;
    out_m->m[7] = y;
    out_m->m[11] = z;
}

void atln_mat4_scale(ATLN_Mat4 *out_m, ATLN_Fixed x, ATLN_Fixed y, ATLN_Fixed z)
{
    atln_mat4_identity(out_m);
    if (out_m == 0) return;
    out_m->m[0] = x;
    out_m->m[5] = y;
    out_m->m[10] = z;
}

void atln_mat4_rotate_x_deg(ATLN_Mat4 *out_m, ATLN_Fixed deg)
{
    ATLN_Fixed s;
    ATLN_Fixed c;
    atln_mat4_identity(out_m);
    if (out_m == 0) return;
    s = atln_matrix_sin_deg(deg);
    c = atln_matrix_cos_deg(deg);
    out_m->m[5] = c;
    out_m->m[6] = -s;
    out_m->m[9] = s;
    out_m->m[10] = c;
}

void atln_mat4_rotate_y_deg(ATLN_Mat4 *out_m, ATLN_Fixed deg)
{
    ATLN_Fixed s;
    ATLN_Fixed c;
    atln_mat4_identity(out_m);
    if (out_m == 0) return;
    s = atln_matrix_sin_deg(deg);
    c = atln_matrix_cos_deg(deg);
    out_m->m[0] = c;
    out_m->m[2] = s;
    out_m->m[8] = -s;
    out_m->m[10] = c;
}

void atln_mat4_rotate_z_deg(ATLN_Mat4 *out_m, ATLN_Fixed deg)
{
    ATLN_Fixed s;
    ATLN_Fixed c;
    atln_mat4_identity(out_m);
    if (out_m == 0) return;
    s = atln_matrix_sin_deg(deg);
    c = atln_matrix_cos_deg(deg);
    out_m->m[0] = c;
    out_m->m[1] = -s;
    out_m->m[4] = s;
    out_m->m[5] = c;
}

void atln_mat4_transform_vec4(ATLN_Vec4 *out_v, const ATLN_Mat4 *m, ATLN_Vec4 v)
{
    ATLN_Vec4 r;
    if (out_v == 0 || m == 0) return;
    r.x = atln_fixed_mul(m->m[0], v.x) + atln_fixed_mul(m->m[1], v.y) + atln_fixed_mul(m->m[2], v.z) + atln_fixed_mul(m->m[3], v.w);
    r.y = atln_fixed_mul(m->m[4], v.x) + atln_fixed_mul(m->m[5], v.y) + atln_fixed_mul(m->m[6], v.z) + atln_fixed_mul(m->m[7], v.w);
    r.z = atln_fixed_mul(m->m[8], v.x) + atln_fixed_mul(m->m[9], v.y) + atln_fixed_mul(m->m[10], v.z) + atln_fixed_mul(m->m[11], v.w);
    r.w = atln_fixed_mul(m->m[12], v.x) + atln_fixed_mul(m->m[13], v.y) + atln_fixed_mul(m->m[14], v.z) + atln_fixed_mul(m->m[15], v.w);
    *out_v = r;
}

void atln_colormat4_identity(ATLN_ColorMat4 *out_m)
{
    int i;
    if (out_m == 0) return;
    i = 0;
    while (i < ATLN_MATRIX4_SIZE) {
        out_m->m[i] = 0;
        i = i + 1;
    }
    out_m->m[0] = ATLN_FIXED_ONE;
    out_m->m[5] = ATLN_FIXED_ONE;
    out_m->m[10] = ATLN_FIXED_ONE;
    out_m->m[15] = ATLN_FIXED_ONE;
}

void atln_colormat4_mul(ATLN_ColorMat4 *out_m, const ATLN_ColorMat4 *a, const ATLN_ColorMat4 *b)
{
    ATLN_ColorMat4 r;
    int row;
    int col;
    int k;
    ATLN_Fixed acc;
    if (out_m == 0 || a == 0 || b == 0) return;
    row = 0;
    while (row < 4) {
        col = 0;
        while (col < 4) {
            acc = 0;
            k = 0;
            while (k < 4) {
                acc = acc + atln_fixed_mul(a->m[row * 4 + k], b->m[k * 4 + col]);
                k = k + 1;
            }
            r.m[row * 4 + col] = acc;
            col = col + 1;
        }
        row = row + 1;
    }
    row = 0;
    while (row < ATLN_MATRIX4_SIZE) {
        out_m->m[row] = r.m[row];
        row = row + 1;
    }
}

void atln_colormat4_apply(ATLN_Vec4 *out_rgba, const ATLN_ColorMat4 *m, ATLN_Vec4 rgba)
{
    ATLN_Vec4 r;
    if (out_rgba == 0 || m == 0) return;
    r.x = atln_fixed_mul(m->m[0], rgba.x) + atln_fixed_mul(m->m[1], rgba.y) + atln_fixed_mul(m->m[2], rgba.z) + atln_fixed_mul(m->m[3], rgba.w);
    r.y = atln_fixed_mul(m->m[4], rgba.x) + atln_fixed_mul(m->m[5], rgba.y) + atln_fixed_mul(m->m[6], rgba.z) + atln_fixed_mul(m->m[7], rgba.w);
    r.z = atln_fixed_mul(m->m[8], rgba.x) + atln_fixed_mul(m->m[9], rgba.y) + atln_fixed_mul(m->m[10], rgba.z) + atln_fixed_mul(m->m[11], rgba.w);
    r.w = atln_fixed_mul(m->m[12], rgba.x) + atln_fixed_mul(m->m[13], rgba.y) + atln_fixed_mul(m->m[14], rgba.z) + atln_fixed_mul(m->m[15], rgba.w);
    *out_rgba = r;
}

ATLN_Result atln_matrix_check_shape(ATLN_Span a, ATLN_Span b)
{
    int i;
    int j;
    if (a.len <= 0 || b.len <= 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    i = 0;
    j = 0;
    while (i < a.len && j < b.len) {
        while (i < a.len && (a.ptr[i] == ' ' || a.ptr[i] == '\t' || a.ptr[i] == '\n' || a.ptr[i] == '\r')) i = i + 1;
        while (j < b.len && (b.ptr[j] == ' ' || b.ptr[j] == '\t' || b.ptr[j] == '\n' || b.ptr[j] == '\r')) j = j + 1;
        if (i >= a.len || j >= b.len) break;
        if ((a.ptr[i] >= 'A' && a.ptr[i] <= 'Z') || (a.ptr[i] >= 'a' && a.ptr[i] <= 'z') || a.ptr[i] == '_') {
            if ((b.ptr[j] >= 'A' && b.ptr[j] <= 'Z') || (b.ptr[j] >= 'a' && b.ptr[j] <= 'z') || b.ptr[j] == '_') {
                while (i < a.len && ((a.ptr[i] >= 'A' && a.ptr[i] <= 'Z') || (a.ptr[i] >= 'a' && a.ptr[i] <= 'z') || (a.ptr[i] >= '0' && a.ptr[i] <= '9') || a.ptr[i] == '_')) i = i + 1;
                while (j < b.len && ((b.ptr[j] >= 'A' && b.ptr[j] <= 'Z') || (b.ptr[j] >= 'a' && b.ptr[j] <= 'z') || (b.ptr[j] >= '0' && b.ptr[j] <= '9') || b.ptr[j] == '_')) j = j + 1;
            } else {
                return ATLN_ERR_SEMANTIC;
            }
        } else {
            if (a.ptr[i] != b.ptr[j]) {
                return ATLN_ERR_SEMANTIC;
            }
            i = i + 1;
            j = j + 1;
        }
    }
    return ATLN_OK;
}
