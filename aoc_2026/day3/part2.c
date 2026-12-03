#include <stdint.h>
#define ARENA_IMPLEMENTATION
#define STRING_IMPLEMENTATION

#include "../../ls_arena.h"
#include "../../ls_string.h"

string read_file(mem_arena *arena, char *path) {
    FILE *fd = fopen(path, "rb");
    if (fd == NULL) {
        printf("failed to open file\n");
        exit(1);
    }

    fseek(fd, 0, SEEK_END);
    uint64_t file_size = ftell(fd);
    fseek(fd, 0, SEEK_SET);

    string file = string_make(arena_push(arena, file_size, true), file_size);

    fread(file.data, 1, file.size, fd);

    return file;
}

typedef struct {
    bool *data;
    uint64_t rows, cols;
} tree_grid;

tree_grid string_to_tree_grid(mem_arena *arena, string text) {
    // assume each line has the same numebr of chars as the first line
    uint64_t col = 0;
    while (text.data[col] != '\n') {
        col++;
    }

    tree_grid grid = {0};

    grid.cols = col;
    grid.rows = text.size / (col + 1);

    grid.data = arena_push(arena, sizeof(bool) * grid.cols * grid.rows, false);

    memset(grid.data, true, grid.rows * grid.cols);

    for (uint64_t i = 0; i < grid.rows; i++) {
        for (uint64_t j = 0; j < grid.cols; j++) {
            grid.data[i * grid.rows + j] &=
                text.data[i * (grid.rows + 1) + j] ^ '.';
        }
    }

    return grid;
}

bool peek_grid(tree_grid grid, int64_t row, int64_t col) {
    if (row >= grid.rows || col >= grid.cols || row < 0 || col < 0) {
        return false;
    }

    return grid.data[row * grid.cols + col];
}

uint64_t check_squares(tree_grid grid, int64_t tl_row, int64_t tl_col,
                       uint64_t length) {
    uint64_t num_squares = 0;

    for (int64_t down_after = 1; down_after <= length; down_after++) {
        int64_t tr_row = tl_row + (length - down_after);
        int64_t tr_col = tl_col + down_after;

        int64_t br_row = tr_row + down_after;
        int64_t br_col = tr_col - (length - down_after);

        int64_t bl_row = tl_row + down_after;
        int64_t bl_col = tl_col - (length - down_after);

        if (peek_grid(grid, tr_row, tr_col) &&
            peek_grid(grid, br_row, br_col) &&
            peek_grid(grid, bl_row, bl_col)) {
            num_squares++;
            // printf("\nFound square\n%lld,%lld %lld,%lld\n%lld,%lld
            // %lld,%lld\n",
            //        tl_row, tl_col, tr_row, tr_col, bl_row, bl_col, br_row,
            //        br_col);

            // printf("Found Square:\n");
            // for (uint64_t i = 0; i < grid.rows; i++) {
            //     for (uint64_t j = 0; j < grid.cols; j++) {
            //         if ((i == tl_row && j == tl_col) ||
            //             (i == tr_row && j == tr_col) ||
            //             (i == br_row && j == br_col) ||
            //             (i == bl_row && j == bl_col)) {
            //             printf("#");
            //         } else {
            //             printf(".");
            //         }
            //     }
            //     printf("\n");
            // }
        }
    }

    return num_squares;
}

uint64_t count_squares(tree_grid grid) {
    uint64_t num_squares = 0;

    for (uint64_t i = 0; i < grid.rows; i++) {
        for (uint64_t j = 0; j < grid.cols; j++) {
            if (grid.data[i * grid.rows + j] != true) {
                continue;
            }

            for (uint64_t side_length = 0; side_length < grid.cols;
                 side_length++) {
                num_squares += check_squares(grid, i, j, side_length);
            }
        }
    }

    return num_squares;
}

int main(void) {
    mem_arena *arena = arena_create(GIGABYTES(1));
    string text = read_file(arena, "input.txt");
    tree_grid grid = string_to_tree_grid(arena, text);

    printf("num_squares: %llu", count_squares(grid));

    return 0;
}
