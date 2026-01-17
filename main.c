#include "hill.h"
#include <stdio.h>

int main() {
    Mat4 key = {{
        4, 1, 3, 5,
        6, 2, 1, 10,
        2, 3, 5, 6,
        11, 12, 6, 2,
    }};

    char text[] = "Hideo Kojima descibes Death Stranding as the first strand-type game.";
    printf("Orignal text: %s\n", text);
    size_t text_length = strlen(text);

    char *cipher = classical_encrypt(text, text_length, &key);
    printf("Cipher text: %s\n", cipher);
    size_t cipher_length = strlen(cipher);

    char *plain = classical_decrypt(cipher, cipher_length, &key);
    printf("Decrypted text: %s\n", plain);
}
