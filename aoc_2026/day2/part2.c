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

uint64_t largest_move(char curr_idx, uint64_t *move_list) {
    for (uint64_t i = 0; i < MAX_STATES; i++) {
        uint64_t largets_step_idx =
            (curr_idx >= i) ? curr_idx - i : MAX_STATES - (i - curr_idx);

        if (move_list[largets_step_idx] > 0) {
            return largets_step_idx;
        }
    }

    printf("largest_move: no move possilbe\n");
    exit(1);
}

uint64_t move(uint64_t curr_idx, uint64_t next_idx) {
    // roygbv

    if (next_idx <= curr_idx) {
        return next_idx + (MAX_STATES - curr_idx);
    } else {
        return next_idx - curr_idx;
    }
}

int main(void) {
    mem_arena *arena = arena_create(GIGABYTES(1));
    string file = read_file(arena, "input.txt");

    uint64_t *move_list =
        arena_push(arena, MAX_STATES * sizeof(uint64_t), true);

    for (uint64_t i = 0; i < file.size; i++) {
        move_list[color_to_idx(file.data[i])]++;
    }

    char curr_idx = 0;
    uint64_t total_moves = 0;

    for (uint64_t i = 0; i < file.size; i++) {
        uint64_t largets_move_idx = largest_move(curr_idx, move_list);
        move_list[largets_move_idx]--;
        total_moves += move(curr_idx, largets_move_idx);
        curr_idx = largets_move_idx;
    }

    printf("Moves: %llu", total_moves);
}
