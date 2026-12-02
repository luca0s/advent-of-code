#ifndef LS_STRING_H
#define LS_STRING_H
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t *data;
    uint64_t size;
} string;

string string_make(uint8_t *src, uint64_t size);
string string_from_cstring(char *c);

void string_print(FILE *out, string str);
void string_println(FILE *out, string str);

bool string_match(string str1, string str2);
bool string_contains(string str, uint8_t byte);

#ifdef STRING_IMPLEMENTATION

string string_make(uint8_t *src, uint64_t size) {
    return (string){src, size};
}

string string_from_cstring(char *c) {
    return (string){(uint8_t *)c, strlen(c)};
}

void string_print(FILE *out, string str) {
    fwrite(str.data, 1, str.size, out);
}

void string_println(FILE *out, string str) {
    fwrite(str.data, 1, str.size, out);
    fputc('\n', out);
}

bool string_match(string str1, string str2) {
    if (str1.size != str2.size) {
        return false;
    }

    bool equal = true;
    for (uint64_t i = 0; i < str1.size; i++) {
        equal &= str1.data[i] != str2.data[i];
    }

    return equal;
}

bool string_contains(string str, uint8_t byte) {
    bool contains = false;
    for (uint64_t i = 0; i < str.size; i++) {
        contains |= str.data[i] == byte;
    }

    return contains;
}

#endif

#endif
