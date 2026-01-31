#include "hill.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static char *to_hex(char *output, const char *text, size_t text_length) {
    char *p = output;
    for (size_t i = 0; i < text_length; ++i) {
        p += sprintf(p, "%02x", (unsigned char)text[i]);
    }

    return output;
}

// Calculates the percentage of bits that are different between two strings.
static double str_bit_diff(const char *a, size_t a_length, 
                           const char *b, size_t b_length) {

    size_t diff_bits = 0;

    size_t shorter, longer;
    if (a_length > b_length) {
        longer  = a_length;
        shorter = b_length;
    } else {
        longer  = b_length;
        shorter = a_length;
    }

    for (size_t i = 0; i < shorter; i++) {
        unsigned char x = a[i] ^ b[i];
        for (int j = 0; j < 8; j++) {
            diff_bits += (x >> j) & 1;
        }
    }

    return diff_bits / (double)(longer * 8);
}

// Helper to filp one bit in key string
static void flip_key_bit(char *out, const char *key, size_t key_len, size_t bit) {
    memcpy(out, key, key_len);
    out[bit / 8] ^= (1 << (bit % 8));
}

// Helper to flip one bit in key matrix
static void flip_mat4_bit(Mat4 *out, const Mat4 *in, size_t bit) {
    memcpy(out, in, sizeof(Mat4));

    unsigned char *bytes = (unsigned char *)out;
    bytes[bit / 8] ^= (1 << (bit % 8));
}

#define MAT_BITS sizeof(Mat4) * 8

static void run_test(const char *text, size_t text_length, const Mat4 key, const char *key_string) {
    double classical_sum = 0.0;
    double enhanced_sum  = 0.0;

    const size_t trials = text_length * 8;
    for (size_t t = 0; t < trials; t++) {
        char altered_text[text_length];
        memcpy(altered_text, text, text_length);
        altered_text[t / 8] ^= (1 << (t % 8));

        // Classical method
        String cipher1 = classical_encrypt(text, text_length, &key);
        String cipher2 = classical_encrypt(altered_text, text_length, &key);
        classical_sum += str_bit_diff(cipher1.chars, cipher1.length,
                                      cipher2.chars, cipher2.length);

        // Enhanced method
        String cipher3 = enhanced_encrypt(text, text_length, key_string);
        String cipher4 = enhanced_encrypt(altered_text, text_length, key_string);
        enhanced_sum  += str_bit_diff(cipher3.chars, cipher3.length,
                                     cipher4.chars, cipher4.length);
    }

    printf("Avalanche effect over %zu trials:\n", trials);
    printf("    Classical method: %.2f%%\n", (classical_sum / trials) * 100.0);
    printf("    Enhanced method:  %.2f%%\n", (enhanced_sum  / trials) * 100.0);
    printf("\n");

    double classical_key_sum = 0.0;
    double enhanced_key_sum  = 0.0;

    // Baseline ciphertexts
    String base_classical = classical_encrypt(text, text_length, &key);
    String base_enhanced  = enhanced_encrypt(text, text_length, key_string);

    for (size_t b = 0; b < MAT_BITS; b++) {
        Mat4 altered_key;
        flip_mat4_bit(&altered_key, &key, b);

        String c = classical_encrypt(text, text_length, &altered_key);
        classical_key_sum += str_bit_diff(
            base_classical.chars, base_classical.length,
            c.chars, c.length
        );
    }

    // Enhanced, flip bits in key string
    size_t key_len  = strlen(key_string);
    size_t key_bits = key_len * 8;

    for (size_t b = 0; b < key_bits; b++) {
        char altered_key[key_len + 1];
        flip_key_bit(altered_key, key_string, key_len, b);

        String c = enhanced_encrypt(text, text_length, altered_key);
        enhanced_key_sum += str_bit_diff(
            base_enhanced.chars, base_enhanced.length,
            c.chars, c.length
        );
    }

    printf("\nKey avalanche effect:\n");
    printf("    Classical method: %.2f%%\n",
           (classical_key_sum / MAT_BITS) * 100.0);
    printf("    Enhanced method:  %.2f%%\n",
           (enhanced_key_sum  / key_bits) * 100.0);
}

static void print_usage(const char *program_name) {
    printf("Usage:\n");
    printf("  %s <text> <key>\n", program_name);
    printf("  %s -t <text> <key>\n", program_name);
    printf("  %s --testing <text> <key>\n", program_name);
    printf("\n");

    printf("Description:\n");
    printf("  Encrypts and decrypts a given text using the Hill cipher with two methods:\n");
    printf("    1. Classical Hill cipher (matrix-based encryption)\n");
    printf("    2. Enhanced Hill cipher (with multiple rounds, cipher block chaining, etc.)\n\n");

    printf("Arguments:\n");
    printf("  <text>    Plain text message to be encrypted.\n");
    printf("  <key>     Key string used to generate the encryption key matrix.\n\n");

    printf("Options:\n");
    printf("  -t, --testing   Run internal tests on avalanche effect and key sensitivity.\n\n");

    printf("Output:\n");
    printf("  For each method, if the testing mode is not enabled, the program prints:\n");
    printf("    - Original text\n");
    printf("    - Cipher text (hex-encoded)\n");
    printf("    - Decrypted text\n\n");
    printf("  If testing mode is enabled, the program prints:\n");
    printf("    - Avalanche effect for plaintext bit flips\n");
    printf("    - Key avalanche effect for single-bit key changes\n\n");

    printf("Example:\n");
    printf("  %s \"HELLO WORLD\" mysecretkey\n", program_name);
    printf("  %s -t \"HELLO WORLD\" mysecretkey\n", program_name);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 0;
    }

    bool testing = false;
    if (strcmp(argv[1], "-t") == 0 || strcmp(argv[1], "--testing") == 0) {
        srand(time(NULL));
        testing = true;
    }

    const char *text       = argv[1 + testing];
    const char *key_string = argv[2 + testing];
    // This is just for demonstration purposes, normally, we would let the user enter a
    // matrix for the key in the classical method.
    const Mat4 key = generate_key(key_string);

    printf("Original text: %s\n\n", text);
    size_t text_length = strlen(text);

    if (testing) {
        run_test(text, text_length, key, key_string);
        return 0;
    }

    {
        printf("Classical method:\n");

        String cipher = classical_encrypt(text, text_length, &key);
        char hex[cipher.length * 2 + 1];
        to_hex(hex, cipher.chars, cipher.length);
        printf("    Cipher text:     %s\n", hex);

        String plain = classical_decrypt(cipher.chars, cipher.length, &key);
        printf("    Decrypted text:  %.*s\n", (int)plain.length, plain.chars);
    }

    {
        printf("\nEnhanced method:\n");

        String cipher = enhanced_encrypt(text, text_length, key_string);
        char hex[cipher.length * 2 + 1];
        to_hex(hex, cipher.chars, cipher.length);
        printf("    Cipher text:     %s\n", hex);

        String plain = enhanced_decrypt(cipher.chars, cipher.length, key_string);
        printf("    Decrypted text:  %.*s\n", (int)plain.length, plain.chars);
    }
}
