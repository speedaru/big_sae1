#ifndef BGL_GRID_H
#define BGL_GRID_H

#include <stddef.h>
#include <stdbool.h>

#include <boggle/export.h>

#define BGL_GRID_NEIGHBOR_COUNT 8
#define BGL_PATH_MAX_LENGTH 8

typedef struct {
    int row;
    int col;
} BglPos;

// a connected, non-repeating sequence of positions (max BGL_PATH_MAX_LENGTH) spelling a word
typedef struct {
    size_t length;
    BglPos positions[BGL_PATH_MAX_LENGTH];
} BglPath;

// weight for one letter, used when generating a random grid
typedef struct {
    char letter;
    double weight;
} BglLetterFrequency;

// L x C grid of letters stored in a flat array
typedef struct {
    int rows;
    int cols;
    char cells[];
} BglGrid;

BGL_API BglGrid* bgl_grid_create(int rows, int cols);

BGL_API void bgl_grid_destroy(BglGrid* grid);

BGL_API void bgl_grid_print(BglGrid* grid);

/**
 * @return true on success
 */
BGL_API bool bgl_grid_generate_random(BglGrid* grid, const BglLetterFrequency* frequencies, size_t frequency_count);

BGL_API char bgl_grid_at(const BglGrid* grid, int row, int col);

BGL_API void bgl_grid_set(BglGrid* grid, int row, int col, char letter);

// fills out_neighbors with the connected neighbors of pos and returns how many were written
BGL_API int bgl_grid_neighbors(const BglGrid* grid, BglPos pos, BglPos out_neighbors[BGL_GRID_NEIGHBOR_COUNT]);

// BGL_API void bgl_path_destroy(BglPath* path);

#endif /* BGL_GRID_H */
