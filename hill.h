#pragma once

#include "matrix.h"
#include <string.h>
#include <stdbool.h>

// The number of possible characters for this algorithm
// Here it is set to all possible 8-bit values
#define BASE                    256
#define CLASSICAL_BLOCK_SIZE    4
#define ENHANCED_BLOCK_SIZE     16
#define ENHANCED_ROUNDS         8

// This is used to return to the user in functions that return a string so the user knows 
// its length.
typedef struct {
    char  *chars;
    size_t length;
} String;

// Checks if a key is reversable.
bool check_key(const Mat4 *key, uint32_t base);
bool key_inv(Mat4 *out, const Mat4 *key);
// Generates a hill matrix key from a SHA256 digest of a string key
Mat4 generate_key(const char *digest);

String classical_encrypt(const char *plain, size_t plain_length, const Mat4 *key);
String classical_decrypt(const char *cipher, size_t cipher_length, const Mat4 *key);

String enhanced_encrypt(const char *plain, size_t plain_length, const char *key_string);
String enhanced_decrypt(const char *cipher, size_t plain_length, const char *key_string);
