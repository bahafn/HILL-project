#include "hill.h"
#include <stdio.h>

int main() {
    const char *key = "Hello, Hideo Kojima!!!!!";

    char text[] = "Hideo Kojima descibes Death Stranding as the first strand-type game.";
    printf("Orignal text: %s\n", text);
    size_t text_length = sizeof(text) / sizeof(*text);

    String c_string = classical_encrypt(text, text_length, key);
    if (!c_string.chars) return 0;

    printf("Cipher text: %s\n", c_string.chars);

    String p_string = classical_decrypt(c_string.chars, c_string.length, key);
    if (!p_string.chars) return 0;

    printf("Decrypted text: %s\n", p_string.chars);
}
