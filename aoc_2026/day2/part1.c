#include <limits.h>
#include <stdint.h>
#define ARENA_IMPLEMENTATION
#define STRING_IMPLEMENTATION

#include "../../ls_arena.h"
#include "../../ls_string.h"

#define MAX_STATES 6ULL

string read_file(mem_arena *arena, char *path) {
    FILE *fd = fopen(path, "rb");
    if (fd == NULL) {
        printf("failed to open file\n");
        exit(1);
    }

    fseek(fd, 0, SEEK_END);
    uint64_t file_size = ftell(fd);
    fseek(fd, 0, SEEK_SET);

    // dont read the trailing newline
    string file =
        string_make(arena_push(arena, file_size - 1, true), file_size - 1);

    fread(file.data, 1, file.size, fd);

    return file;
}

uint64_t color_to_idx(char c) {
    switch (c) {
    case 'r':
        return 0;
    case 'o':
        return 1;
    case 'y':
        return 2;
    case 'g':
        return 3;
    case 'b':
        return 4;
    case 'v':
        return 5;
    default:
        printf("invalid color: %c", c);
        exit(1);
    }
}

uint64_t move(char curr_state, char next_state) {
    // roygbv
    uint64_t curr_idx = color_to_idx(curr_state);
    uint64_t next_idx = color_to_idx(next_state);

    if (next_idx <= curr_idx) {
        return next_idx + (MAX_STATES - curr_idx);
    } else {
        return next_idx - curr_idx;
    }
}

int main(void) {
    mem_arena *arena = arena_create(GIGABYTES(1));
    string file = read_file(arena, "input.txt");

    char curr_state = 'r';
    uint64_t total_moves = 0;
    for (uint64_t i = 0; i < file.size; i++) {
        char next_state = file.data[i];
        total_moves += move(curr_state, next_state);
        curr_state = next_state;
    }

    printf("Moves: %llu", total_moves);
}
