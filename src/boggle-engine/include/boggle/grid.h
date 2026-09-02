#ifndef BGL_GRID_H
#define BGL_GRID_H

#include <stddef.h>

#include "boggle/export.h"

#ifdef __cplusplus
extern "C" {
#endif

/* A single cell coordinate on a grid (0-indexed). */
typedef struct {
    int row;
    int col;
} BglPos;

/* An 8-connected, non-repeating sequence of positions spelling out a word. */
typedef struct {
    BglPos* positions;
    size_t length;
} BglPath;

/* Draw weight for one letter, used when generating a random grid. */
typedef struct {
    char letter;
    double weight;
} BglLetterFrequency;

/* An L x C grid of letters, stored row-major in a flat array. */
typedef struct {
    int rows;
    int cols;
    char* cells; /* rows * cols entries; cells[row * cols + col] */
} BglGrid;

BGL_API BglGrid* bgl_grid_create(int rows, int cols);

BGL_API BglGrid* bgl_grid_generate_random(
    int rows,
    int cols,
    const BglLetterFrequency* frequencies,
    size_t frequency_count
);

BGL_API void bgl_grid_destroy(BglGrid* grid);

BGL_API char bgl_grid_at(const BglGrid* grid, int row, int col);

BGL_API void bgl_grid_set(BglGrid* grid, int row, int col, char letter);

/* Fills out_neighbors with the in-bounds 8-connected neighbors of pos and
 * returns how many were written (at most 8). */
BGL_API int bgl_grid_neighbors(
    const BglGrid* grid,
    BglPos pos,
    BglPos out_neighbors[8]
);

BGL_API void bgl_path_destroy(BglPath* path);

#ifdef __cplusplus
}
#endif

#endif /* BGL_GRID_H */
