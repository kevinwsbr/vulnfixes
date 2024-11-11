#include <stdio.h>
#include <string.h>

int get_string_length(const char* str);

int main() {
    const char *str = "Hello World!";
    int length;

    // Get the length of the input string.
    length = get_string_length(str);

    printf("The length of \"%s\" is %d bytes.\n", str, length);

    return 0;
}

int get_string_length(const char* str) {
    // Return the number of bytes in the input string.
    return strlen(str) * sizeof(char);
}
