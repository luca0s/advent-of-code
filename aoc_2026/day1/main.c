#define ARENA_IMPLEMENTATION
#define STRING_IMPLEMENTATION
#include "../../ls_arena.h"
#include "../../ls_string.h"
#include <stdint.h>
#include <stdio.h>

#define MAX_INPUT 1000

string read_file(mem_arena *arena, char *path) {
    FILE *fd = fopen(path, "rb");

    if (fd == NULL) {
        perror("read_file");
        exit(1);
    }

    fseek(fd, 0, SEEK_END);
    uint64_t file_size = ftell(fd);
    fseek(fd, 0, SEEK_SET);

    string file = string_make(arena_push(arena, file_size, true), file_size);

    fread(file.data, sizeof(uint8_t), file_size, fd);

    fclose(fd);

    return file;
}

void process_input(uint64_t *array, string file) {
#ifdef PART_ONE
    memset(array, 0, sizeof(uint64_t) * MAX_INPUT);
#else
    memset(array, UINT64_MAX, sizeof(uint64_t) * MAX_INPUT);
#endif

    uint64_t pos = 0;
    while (pos < file.size) {
        uint64_t num = 0;
        while (file.data[pos] != '\n') {
            num = num * 10 + (file.data[pos] - '0');
            pos++;
        }
        pos++;

#ifdef PART_ONE
        array[num]++;
#else
        if (array[num] == UINT64_MAX) {
            array[num] = 0;
        }
        array[num]++;
#endif
    }

    uint64_t first = 0, second = 0, third = 0;
#ifdef PART_ONE
    for (uint64_t i = 0; i < MAX_INPUT; i++) {
        if (array[i] >= array[first]) {
            third = second;
            second = first;
            first = i;
        } else if (array[i] >= array[second]) {
            third = second;
            second = i;
        } else if (array[i] >= array[third]) {
            third = i;
        }
    }
#else
    for (uint64_t i = 0; i < MAX_INPUT; i++) {
        if (array[i] <= array[first]) {
            third = second;
            second = first;
            first = i;
        } else if (array[i] <= array[second]) {
            third = second;
            second = i;
        } else if (array[i] <= array[third]) {
            third = i;
        }
    }
#endif

    printf("The numbers are: %llu, %llu, %llu\n The result is %llu", first,
           second, third, first * second * third);
}

int main(void) {
    mem_arena *arena = arena_create(GIGABYTES(1));
    string file = read_file(arena, "input.txt");

    uint64_t *array = arena_push(arena, sizeof(uint64_t) * MAX_INPUT, true);

    process_input(array, file);
}
