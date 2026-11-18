#ifndef BGL_GRID_H
#define BGL_GRID_H

#include <stddef.h>
#include <stdbool.h>

#include <boggle/export.h>
#include <boggle/word.h>

#define BGL_GRID_NEIGHBOR_COUNT 8
#define BGL_PATH_MAX_LENGTH 32
#define BGL_WORD_MAX_LEN (BGL_PATH_MAX_LENGTH * BGL_LETTER_MAX_LEN)

typedef struct {
    int row;
    int col;
} BglPos;

// a connected, non-repeating sequence of positions (max BGL_PATH_MAX_LENGTH) spelling a word
typedef struct {
    size_t length;
    BglPos positions[BGL_PATH_MAX_LENGTH];
} BglPath;

// grid stored in a flat array
typedef struct {
    int rows;
    int cols;
    BglLetter cells[];
} BglGrid;

BGL_API BglGrid* bgl_grid_create(int rows, int cols);

BGL_API void bgl_grid_destroy(BglGrid* grid);

BGL_API void bgl_grid_print(BglGrid* grid);

// prints all cells
BGL_API void bgl_grid_print_line(const BglGrid* grid);

BGL_API BglGrid* bgl_grid_from_cells(int rows, int cols, const char** cells, size_t cell_count);

/** returns true on success */
BGL_API bool bgl_grid_generate_random(BglGrid* grid, const BglLetterFreq* frequencies, size_t frequency_count);

// returns NULL if (row, col) is outside of the grid
BGL_API const BglLetter* bgl_grid_at(const BglGrid* grid, int row, int col);

// stores 1 or 2 letters (uppercased) in the cell, returns false and doesn't touch the cell if invalid
BGL_API bool bgl_grid_set(BglGrid* grid, int row, int col, const char* letters);

// fills out_neighbors with the connected neighbors of pos and returns how many were written
BGL_API int bgl_grid_neighbors(const BglGrid* grid, BglPos pos, BglPos out_neighbors[BGL_GRID_NEIGHBOR_COUNT]);

// BGL_API void bgl_path_destroy(BglPath* path);

#endif /* BGL_GRID_H */
