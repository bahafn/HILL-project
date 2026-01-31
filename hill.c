#include "hill.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include "matrix.h"
#include "sha256.h"

#define SBOX_COLS 16
static const uint8_t SBOX[256] = {
//   0   1   2   3   4   5   6   7   8   9   A   B   C   D   E   F
    0x4,0xF,0xE,0x2,0x1,0x5,0xC,0x0,0xB,0x9,0x8,0x6,0x3,0x7,0xA,0xD, // 0
    0x1,0xC,0x0,0x5,0x6,0x8,0xE,0xB,0xD,0x3,0x7,0xA,0x9,0x2,0x4,0xF, // 1
    0x3,0xD,0x6,0xA,0x9,0x7,0x4,0xF,0x5,0x0,0x2,0x1,0xC,0x8,0xB,0xE, // 2
    0x7,0xB,0x8,0x9,0x3,0x2,0xA,0xD,0xC,0xF,0xE,0x4,0x0,0x5,0x6,0x1, // 3
    0xF,0xA,0x9,0x4,0xD,0xE,0xB,0x2,0x8,0xC,0x3,0x7,0x6,0x0,0x1,0x5, // 4
    0x5,0x1,0xB,0x3,0x4,0x0,0x8,0x9,0x6,0x2,0xF,0xD,0x7,0xC,0xE,0xA, // 5
    0x0,0xE,0x7,0x6,0xF,0xC,0x1,0x3,0x4,0xA,0x5,0x9,0x2,0xD,0x8,0xB, // 6
    0x2,0x8,0xD,0xC,0x7,0xA,0x5,0x6,0x1,0xE,0x0,0xB,0x4,0xF,0x3,0x9, // 7
    0x6,0x4,0x5,0x8,0xC,0xF,0x9,0x1,0x0,0xB,0xD,0xE,0xA,0x3,0x7,0x2, // 8
    0xD,0x0,0xC,0xB,0x2,0x3,0x7,0x4,0xA,0x1,0x9,0x8,0xF,0xE,0x5,0x6, // 9
    0x9,0x2,0xA,0x7,0x8,0xD,0x6,0xE,0x3,0x5,0x4,0xF,0xB,0x1,0xC,0x0, // A
    0xE,0x3,0x1,0xF,0xA,0xB,0x0,0x5,0x7,0x6,0xC,0x2,0x8,0x9,0xD,0x4, // B
    0x8,0x7,0x4,0xE,0x5,0x6,0x2,0xC,0xF,0xD,0xB,0x0,0x1,0xA,0x9,0x3, // C
    0xC,0x6,0x2,0x0,0xB,0x9,0xD,0xA,0xE,0x8,0x1,0x3,0x5,0x4,0xF,0x7, // D
    0xA,0x5,0x3,0xD,0x0,0x1,0xF,0x7,0x9,0x4,0x6,0xC,0xE,0xB,0x2,0x8, // E
    0xB,0x9,0xF,0x1,0xE,0x4,0x3,0x8,0x2,0x7,0xA,0x5,0xD,0x6,0x0,0xC  // F
};

inline static uint8_t use_sbox(uint8_t x, uint8_t y) {
    uint8_t x1 = (x >> 4) & 0xF;
    uint8_t x2 = x & 0xF;
    uint8_t y1 = (y >> 4) & 0xF;
    uint8_t y2 = y & 0xF;

    uint8_t r_val = (SBOX[y1 + x1 * SBOX_COLS] << 4) & 0xF0;
    uint8_t l_val = SBOX[y2 + x2 * SBOX_COLS] & 0xF;

    return r_val | l_val;
}

static uint8_t INV_SBOX[256];

// Builds INV_SBOX
__attribute__((constructor))
static void init_inv_sbox(void) {
    for (int x = 0; x < 256; x++) {
        for (int y = 0; y < 256; y++) {
            if (use_sbox(x, y) == (uint8_t)y) {
                INV_SBOX[(x << 8) | y] = y;
            }
        }
    }
}

static uint8_t use_inv_sbox(uint8_t key, uint8_t y) {
    uint8_t k1 = key >> 4;
    uint8_t k2 = key & 0xF;

    uint8_t y1 = y >> 4;
    uint8_t y2 = y & 0xF;

    uint8_t x1 = 0, x2 = 0;

    for (int i = 0; i < 16; i++) {
        if (SBOX[k1 * 16 + i] == y1) x1 = i;
        if (SBOX[k2 * 16 + i] == y2) x2 = i;
    }

    return (x1 << 4) | x2;
}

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

// Calculates the multiplication between two matrices and then does
// m[i][j] = mod(m[i][j], base) for each element in the matrix
static void mat4_mul_mod(Mat4 *out, const Mat4 *a, const Mat4 *b, uint64_t base) {
    mat4_mul(out, a, b);
    for (int i = 0; i < 16; i++) {
        out->v[i] = mod(out->v[i], base);
    }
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

Mat4 key_complement(const Mat4 *key) {
    // Calculate 2s complement of the key
    // TODO: Maybe a better name for this
    Mat4 key_comp;
    for (int i = 0; i < ENHANCED_BLOCK_SIZE; i++) {
        key_comp.v[i] = mod(-key->v[i], BASE);
    }

    return key_comp;
}

// Turns 8 bytes of a string to 64-bit int
static uint64_t to_uint64(const unsigned char *bytes) {
    uint64_t val = 0;
    for (int i = 0; i < 8; i++) {
        val <<= 8;
        val |= bytes[i];
    }

    return val;
}

Mat4 generate_key(const char *key_string) {
    char digest[SHA256_BYTES_SIZE];
    Mat4 key = {0};
    sha256_bytes(key_string, strlen(key_string), digest);

    while (true) {
        // Contains d1, d2, d3, d4 which are splits of the digest
        uint64_t d[4];
        for (int i = 0; i < 4; i++) {
            d[i] = to_uint64((unsigned char *)&digest[i * 8]);
        }

        typedef union {
            uint64_t value;
            uint8_t  splits[8];
        } u64_u8_union;

        u64_u8_union R12 = { .value = d[0] ^ d[3] };
        u64_u8_union R34 = { .value = d[1] ^ d[2] };

        for (int i = 0; i < 8; i++) {
            key.v[7 - i] = R12.splits[i];
            key.v[15 - i] = R34.splits[i];
        }

        if (check_key(&key, BASE)) return key;

        sha256_bytes(digest, SHA256_BYTES_SIZE, digest);
    }
}

// Fills the string from its start to length with ch value
static void fill_with_char(char *out, size_t length, char ch) {
    for (size_t i = 0; i < length; i++) {
        out[i] = ch;
    }
}

String classical_encrypt(const char *plain, size_t plain_length, const Mat4 *key) {
    if (!check_key(key, BASE)) {
        printf("Key is not reversible, can't encrypt.\n");
        return (String) { .length = 0 };
    }

    size_t cipher_length = (plain_length + (CLASSICAL_BLOCK_SIZE - 1)) / CLASSICAL_BLOCK_SIZE * CLASSICAL_BLOCK_SIZE;
    char *cipher = malloc(cipher_length);

    for (size_t i = 0; i < cipher_length; i += CLASSICAL_BLOCK_SIZE) {
        char block[CLASSICAL_BLOCK_SIZE];
        fill_with_char(block, CLASSICAL_BLOCK_SIZE, ' ');

        size_t copy_size = (i + CLASSICAL_BLOCK_SIZE <= plain_length) ? CLASSICAL_BLOCK_SIZE : (plain_length - i);
        memcpy(block, &plain[i], copy_size);

        Vec4 block_vec = {
            .x = (uint8_t)block[0],
            .y = (uint8_t)block[1],
            .z = (uint8_t)block[2],
            .w = (uint8_t)block[3]
        };

        Vec4 out;
        mat4_mul_vec(&out, key, &block_vec);

        for (int j = 0; j < CLASSICAL_BLOCK_SIZE; j++) {
            out.v[j] = mod((int32_t)out.v[j], BASE);
            cipher[i + j] = (uint8_t)out.v[j];
        }
    }

    return (String) {
        cipher,
        cipher_length,
    };
}

String classical_decrypt(const char *cipher, size_t cipher_length, const Mat4 *key) {
    assert(cipher_length % CLASSICAL_BLOCK_SIZE == 0 && "Cipher text length must be a multiple of the block size (4)");

    // TODO: Better name for this.
    Mat4 inv_key;
    if (!key_inv(&inv_key, key)) {
        printf("Key is not reversible, can't decrypt using it.\n");
        return (String) { .length = 0 };
    }

    char *plain = malloc(cipher_length * sizeof(*plain));
    for (size_t i = 0; i < cipher_length; i += CLASSICAL_BLOCK_SIZE) {
        char block[CLASSICAL_BLOCK_SIZE];
        memcpy(block, &cipher[i], CLASSICAL_BLOCK_SIZE);

        Vec4 block_vec = {
            .x = (uint8_t)block[0],
            .y = (uint8_t)block[1],
            .z = (uint8_t)block[2],
            .w = (uint8_t)block[3]
        };

        Vec4 out;
        mat4_mul_vec(&out, &inv_key, &block_vec);

        for (int j = 0; j < CLASSICAL_BLOCK_SIZE; j++) {
            out.v[j] = mod((int32_t)out.v[j], BASE);
            plain[i + j] = (uint8_t)out.v[j];
        }
    }

    return (String) {
        plain,
        cipher_length,
    };
}

String enhanced_encrypt(const char *plain, size_t plain_length, const char *key_string) {
    size_t cipher_length = (plain_length + (ENHANCED_BLOCK_SIZE - 1)) / ENHANCED_BLOCK_SIZE * ENHANCED_BLOCK_SIZE;

    char *cipher = malloc(cipher_length);

    Mat4 key = generate_key(key_string);
    Mat4 key_comp = key_complement(&key);
    Mat4 prev_block = {0};

    Mat4 E3;
    mat4_mul_mod(&E3, &key, &key_comp, BASE);

    for (size_t i = 0; i < cipher_length; i += ENHANCED_BLOCK_SIZE) {
        Mat4 plain_block;
        for (int j = 0; j < ENHANCED_BLOCK_SIZE; j++) {
            size_t idx = i + j;
            plain_block.v[j] = (idx < plain_length) ? (uint8_t)plain[idx] : ' ';
        }

        mat4_shift_rows_up(&plain_block);

        Mat4 E1;
        mat4_mul_mod(&E1, &key, &plain_block, BASE);

        for (int j = 0; j < ENHANCED_BLOCK_SIZE; j++) {
            E1.v[j] ^= prev_block.v[j];
        }

        mat4_shift_rows_up(&E1);

        Mat4 E2;
        mat4_mul_mod(&E2, &key, &E1, BASE);

        for (int j = 0; j < ENHANCED_BLOCK_SIZE; j++) {
            plain_block.v[j] = E2.v[j] ^ E3.v[j];
        }

        mat4_shift_rows_up(&plain_block);

        for (int j = 0; j < ENHANCED_BLOCK_SIZE; j++) {
            plain_block.v[j] = use_sbox(key_comp.v[j], plain_block.v[j]);
        }

        mat4_shift_rows_up(&plain_block);

        for (int j = 0; j < ENHANCED_BLOCK_SIZE; j++) {
            plain_block.v[j] ^= E3.v[j] ^ prev_block.v[j];
        }

        for (int j = 0; j < ENHANCED_BLOCK_SIZE; j++) {
            cipher[i + j] = (uint8_t)plain_block.v[j];
        }

        prev_block = plain_block;
    }

    return (String){
        cipher,
        cipher_length
    };
}

String enhanced_decrypt(const char *cipher, size_t cipher_length, const char *key_string) {
    assert(cipher_length % ENHANCED_BLOCK_SIZE == 0);

    char *plain = malloc(cipher_length);

    Mat4 key = generate_key(key_string);
    Mat4 key_comp = key_complement(&key);

    Mat4 inv_key;
    assert(key_inv(&inv_key, &key));

    Mat4 prev_block = {0};

    Mat4 E3;
    mat4_mul_mod(&E3, &key, &key_comp, BASE);

    for (size_t i = 0; i < cipher_length; i += ENHANCED_BLOCK_SIZE) {
        Mat4 cipher_block;
        for (int j = 0; j < ENHANCED_BLOCK_SIZE; j++) {
            cipher_block.v[j] = (uint8_t)cipher[i + j];
        }

        Mat4 current_cipher = cipher_block;

        for (int j = 0; j < ENHANCED_BLOCK_SIZE; j++) {
            cipher_block.v[j] ^= E3.v[j] ^ prev_block.v[j];
        }

        mat4_shift_rows_down(&cipher_block);

        for (int j = 0; j < ENHANCED_BLOCK_SIZE; j++) {
            cipher_block.v[j] = use_inv_sbox(key_comp.v[j], cipher_block.v[j]);
        }

        mat4_shift_rows_down(&cipher_block);

        for (int j = 0; j < ENHANCED_BLOCK_SIZE; j++) {
            cipher_block.v[j] ^= E3.v[j];
        }

        Mat4 E1;
        mat4_mul_mod(&E1, &inv_key, &cipher_block, BASE);

        mat4_shift_rows_down(&E1);

        for (int j = 0; j < ENHANCED_BLOCK_SIZE; j++) {
            E1.v[j] ^= prev_block.v[j];
        }

        Mat4 plain_text;
        mat4_mul_mod(&plain_text, &inv_key, &E1, BASE);

        mat4_shift_rows_down(&plain_text);

        for (int j = 0; j < ENHANCED_BLOCK_SIZE; j++) {
            plain[i + j] = (uint8_t)plain_text.v[j];
        }

        prev_block = current_cipher;
    }

    return (String){
        plain,
        cipher_length
    };
}
