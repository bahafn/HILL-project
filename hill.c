#include "hill.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

// Helper greatest common divsor function
static int32_t gcd(int32_t a, int32_t b) {
    if (a == b) return a;

    if (a < b) {
        int32_t temp = a;
        a = b;
        b = temp;
    }

    if (b == 0) return abs(a);

    while (b != 0) {
        int32_t mod = a % b;
        a = b;
        b = mod;
    }

    return a;
}

// Implments the Extended Euclidean Algorithm
static int32_t egcd(int32_t a, int32_t b, int32_t *x, int32_t *y) {
    int32_t x0 = 1, y0 = 0;
    int32_t x1 = 0, y1 = 1;

    while (b != 0) {
        int32_t q = a / b;

        int32_t r = a % b;
        a = b;
        b = r;

        int32_t tmp;

        tmp = x0 - q * x1;
        x0 = x1;
        x1 = tmp;

        tmp = y0 - q * y1;
        y0 = y1;
        y1 = tmp;
    }

    *x = x0;
    *y = y0;
    return a;
}

static int32_t mod(int32_t a, int32_t m) {
    int32_t r = a % m;
    return (r < 0) ? r + m : r;
}

// Returns 1 if the key is inverseable and 0 if not
static int32_t mod_inverse(int32_t n, int32_t base, int32_t *int_out) {
    int32_t x, y;
    int32_t g = egcd(n, base, &x, &y);

    if (g != 1) {
        return 0;
    }

    *int_out = mod(x, base);
    return 1;
}

bool check_key(const Mat4 *key, uint32_t base) {
    int64_t d = mat4_det(key);
    return gcd(d, base) == 1;
}

bool key_inv(Mat4 *out, const Mat4 *key) {
    int64_t det = mat4_det(key);
    det = mod(det, BASE);

    int det_inv;
    if (!mod_inverse(det, BASE, &det_inv)) {
        return false;
    }

    int64_t sub[3][3];
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            int sub_r = 0;
            for (int i = 0; i < 4; i++) {
                if (i == row) continue;

                int sub_c = 0;
                for (int j = 0; j < 4; j++) {
                    if (j == col) continue;

                    sub[sub_r][sub_c++] = key->m[i][j];
                }
                sub_r++;
            }

            int sign = ((row + col) % 2 == 0) ? 1 : -1;
            out->m[row][col] = sign * mat3_det(sub);
        }
    }

    mat4_transpose(out);

    // Multiply by modular inverse of determinant (mod BASE)
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            out->m[i][j] = mod(out->m[i][j] * det_inv, BASE);
        }
    }

    return true;
}

char *classical_encrypt(const char *plain, size_t plain_length, const Mat4 *key) {
    if (!check_key(key, BASE)) {
        printf("Key is not reversible, can't encrypt.\n");
        return NULL;
    }

    size_t cipher_length = (plain_length + (BLOCK_SIZE - 1)) / BLOCK_SIZE * BLOCK_SIZE;
    char *cipher = malloc(cipher_length);

    for (size_t i = 0; i < cipher_length; i += BLOCK_SIZE) {
        char block[BLOCK_SIZE] = "    ";
        size_t copy_size = (i + BLOCK_SIZE <= plain_length) ? BLOCK_SIZE : (plain_length - i);
        memcpy(block, plain + i, copy_size);

        Vec4 block_vec = {
            .x = (uint8_t)block[0],
            .y = (uint8_t)block[1],
            .z = (uint8_t)block[2],
            .w = (uint8_t)block[3]
        };

        Vec4 out;
        mat4_mul_vec(&out, key, &block_vec);

        for (int j = 0; j < BLOCK_SIZE; j++) {
            out.v[j] = mod((int32_t)out.v[j], BASE);
            cipher[i + j] = (uint8_t)out.v[j];
        }
    }

    return cipher;
}

char *classical_decrypt(const char *cipher, size_t cipher_length, const Mat4 *key) {
    assert(cipher_length % BLOCK_SIZE == 0 && "Cipher text length must be a multiple of the block size");

    // TODO: Better name for this.
    Mat4 inv_key;
    if (!key_inv(&inv_key, key)) {
        printf("Key is not reversible, can't decrypt using it.\n");
        return NULL;
    }

    char *plain = malloc(cipher_length * sizeof(*plain));
    for (size_t i = 0; i < cipher_length; i += BLOCK_SIZE) {
        char block[BLOCK_SIZE];
        memcpy(block, &cipher[i], BLOCK_SIZE);

        Vec4 block_vec = {
            .x = (uint8_t)block[0],
            .y = (uint8_t)block[1],
            .z = (uint8_t)block[2],
            .w = (uint8_t)block[3]
        };

        Vec4 out;
        mat4_mul_vec(&out, &inv_key, &block_vec);

        for (int j = 0; j < BLOCK_SIZE; j++) {
            out.v[j] = mod((int32_t)out.v[j], BASE);
            plain[i + j] = (uint8_t)out.v[j];
        }
    }

    return plain;
}
