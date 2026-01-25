#pragma once

#include <stdint.h>

typedef union {
    struct {
        int64_t x, y, z, w;
    };
    int64_t v[4];
} Vec4;

typedef union {
    int64_t v[16];
    int64_t m[4][4];
} Mat4;

void mat4_print(const Mat4 *m);

void mat4_mul(Mat4 *out, const Mat4 *m1, const Mat4 *m2);
void mat4_mul_vec(Vec4 *out, const Mat4 *m, const Vec4 *v);

void mat4_transpose(Mat4 *mat);
void mat4_inv(Mat4 *out, const Mat4 *m);
void mat4_shift_rows_up(Mat4 *mat);
void mat4_shift_rows_down(Mat4 *mat);

int64_t mat4_det(const Mat4 *m);
int64_t mat3_det(const int64_t m[3][3]);

void vec4_print(const Vec4 v);
