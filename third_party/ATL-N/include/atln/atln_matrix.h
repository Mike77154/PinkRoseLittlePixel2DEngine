#ifndef ATLN_MATRIX_H
#define ATLN_MATRIX_H

#include "atln_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ATLN_MATRIX4_SIZE 16

typedef struct ATLN_Mat4 {
    ATLN_Fixed m[ATLN_MATRIX4_SIZE];
} ATLN_Mat4;

typedef struct ATLN_Vec4 {
    ATLN_Fixed x;
    ATLN_Fixed y;
    ATLN_Fixed z;
    ATLN_Fixed w;
} ATLN_Vec4;

typedef struct ATLN_ColorMat4 {
    ATLN_Fixed m[ATLN_MATRIX4_SIZE];
} ATLN_ColorMat4;

void atln_mat4_identity(ATLN_Mat4 *out_m);
void atln_mat4_copy(ATLN_Mat4 *out_m, const ATLN_Mat4 *in_m);
void atln_mat4_mul(ATLN_Mat4 *out_m, const ATLN_Mat4 *a, const ATLN_Mat4 *b);
void atln_mat4_offset(ATLN_Mat4 *out_m, ATLN_Fixed x, ATLN_Fixed y, ATLN_Fixed z);
void atln_mat4_scale(ATLN_Mat4 *out_m, ATLN_Fixed x, ATLN_Fixed y, ATLN_Fixed z);
void atln_mat4_rotate_x_deg(ATLN_Mat4 *out_m, ATLN_Fixed deg);
void atln_mat4_rotate_y_deg(ATLN_Mat4 *out_m, ATLN_Fixed deg);
void atln_mat4_rotate_z_deg(ATLN_Mat4 *out_m, ATLN_Fixed deg);
void atln_mat4_transform_vec4(ATLN_Vec4 *out_v, const ATLN_Mat4 *m, ATLN_Vec4 v);
void atln_colormat4_identity(ATLN_ColorMat4 *out_m);
void atln_colormat4_mul(ATLN_ColorMat4 *out_m, const ATLN_ColorMat4 *a, const ATLN_ColorMat4 *b);
void atln_colormat4_apply(ATLN_Vec4 *out_rgba, const ATLN_ColorMat4 *m, ATLN_Vec4 rgba);
ATLN_Fixed atln_matrix_sin_deg(ATLN_Fixed deg);
ATLN_Fixed atln_matrix_cos_deg(ATLN_Fixed deg);
ATLN_Result atln_matrix_check_shape(ATLN_Span a, ATLN_Span b);

#ifdef __cplusplus
}
#endif

#endif
