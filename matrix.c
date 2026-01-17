#include "matrix.h"

#include <stdio.h>

void mat4_print(const Mat4 *m) {
    for (int i = 0; i < 16; i++) {
        printf("%4zu ", m->v[i]);

        if ((i + 1) % 4 == 0) {
            printf("\n");
        }
    }
}

void mat4_mul_vec(Vec4 *out, const Mat4 *m, const Vec4 *v) {
    out->x = m->m[0][0] * v->x + m->m[0][1] * v->y + m->m[0][2] * v->z + m->m[0][3] * v->w;
    out->y = m->m[1][0] * v->x + m->m[1][1] * v->y + m->m[1][2] * v->z + m->m[1][3] * v->w;
    out->z = m->m[2][0] * v->x + m->m[2][1] * v->y + m->m[2][2] * v->z + m->m[2][3] * v->w;
    out->w = m->m[3][0] * v->x + m->m[3][1] * v->y + m->m[3][2] * v->z + m->m[3][3] * v->w;
}

// Hardcoded calculation of a 3x3 matrix determinant since it is faster that making a general function
int64_t mat3_det(const int64_t m[3][3]) {
    return
        m[0][0] * (m[1][1]*m[2][2] - m[1][2]*m[2][1]) -
        m[0][1] * (m[1][0]*m[2][2] - m[1][2]*m[2][0]) +
        m[0][2] * (m[1][0]*m[2][1] - m[1][1]*m[2][0]);
}

void mat4_transpose(Mat4 *mat) {
    for (int i = 0; i < 4; i++) {
        for (int j = i + 1; j < 4; j++) {
            int64_t temp = mat->m[i][j];
            mat->m[i][j] = mat->m[j][i];
            mat->m[j][i] = temp;
        }
    }
}

int64_t mat4_det(const Mat4 *m) {
    int64_t d = 0;
    int8_t sign = 1;

    // The sub matrix
    int64_t sub[3][3];
    for (int col = 0; col < 4; col++) {
        for (int i = 1; i < 4; i++) {
            int sub_col = 0;
            for (int j = 0; j < 4; j++) {
                if (j == col) continue;

                sub[i - 1][sub_col++] = m->m[i][j];
            }
        }

        d += sign * m->m[0][col] * mat3_det(sub);
        sign *= -1;
    }

    return d;
}

void vec4_print(const Vec4 v) {
    for (int i = 0; i < 4; i++) {
        printf("%zu ", v.v[i]);
    }
}
