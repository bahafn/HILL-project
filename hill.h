#include "matrix.h"
#include <string.h>
#include <stdbool.h>

// The number of possible characters for this algorithm
// Here it is set to all possible 8-bit values
#define BASE        256
#define BLOCK_SIZE  4

// Checks if a key is reversable.
bool check_key(const Mat4 *key, uint32_t base);
bool key_inv(Mat4 *out, const Mat4 *key);

char *classical_encrypt(const char *plain, size_t plain_length, const Mat4 *key);
char *classical_decrypt(const char *cipher, size_t cipher_length, const Mat4 *key);

char *enhanced_encrypt();
char *enhanced_decrypt();
