#include "hill.h"
#include <stdio.h>

char *to_hex(char *output, const char *text, size_t text_length) {
    char *p = output;
    for (size_t i = 0; i < text_length; ++i) {
        p += sprintf(p, "%02x", (unsigned char)text[i]);
    }

    return output;
}

static void print_usage(const char *program_name) {
    printf("Usage\n");
}

int main(int argc, char **argv) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 0;
    }

    if (strcmp(argv[1], "--test") == 0) {
        printf("Running test...\n");
        return 0;
    }

    const char *text       = argv[1];
    const char *key_string = argv[2];
    // This is just for demonstration purposes, normally, we would let the user enter a 
    // matrix for the key in the classical method.
    const Mat4 key = generate_key(key_string);

    printf("Orignal text: %s\n\n", text);
    size_t text_length = strlen(text);

    {
        printf("Classical method:\n");

        String cipher = classical_encrypt(text, text_length, &key);
        char hex[cipher.length * 2 + 1];
        to_hex(hex, cipher.chars, cipher.length);
        printf("    Cipher text:    %s\n", hex);

        String plain = classical_decrypt(cipher.chars, cipher.length, &key);
        printf("    Decrypted text: %.*s\n", (int)plain.length, plain.chars);
    }

    {
        printf("\nEnhanced method:\n");

        String cipher = enhanced_encrypt(text, text_length, key_string);
        char hex[cipher.length * 2 + 1];
        to_hex(hex, cipher.chars, cipher.length);
        printf("    Cipher text:    %s\n", hex);

        String plain = enhanced_decrypt(cipher.chars, cipher.length, key_string);
        printf("    Decrypted text: %.*s\n", (int)plain.length, plain.chars);
    }
}
