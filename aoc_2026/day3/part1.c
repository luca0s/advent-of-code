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

bool peek_grid(tree_grid grid, uint64_t row, uint64_t col) {
    if (row > grid.rows || col > grid.cols) {
        return false;
    }

    return grid.data[row * grid.cols + col];
}

uint64_t count_squares(tree_grid grid) {
    uint64_t num_squares = 0;

    for (uint64_t i = 0; i < grid.rows; i++) {
        for (uint64_t j = 0; j < grid.cols; j++) {
            if (grid.data[i * grid.rows + j] != true) {
                continue;
            }

            uint64_t k = j + 1;
            while (k < grid.cols) {
                if (grid.data[i * grid.rows + k] == true) {
                    uint64_t side_length = k - j;

                    if (peek_grid(grid, i + side_length, j) &&
                        peek_grid(grid, i + side_length, j + side_length)) {
                        num_squares++;
                    }
                }

                k++;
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
