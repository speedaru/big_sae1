#ifndef BOGGLE_GRID_H
#define BOGGLE_GRID_H

#include <stddef.h>

#include "boggle/export.h"

#ifdef __cplusplus
extern "C" {
#endif

/* A single cell coordinate on a grid (0-indexed). */
typedef struct {
    int row;
    int col;
} BogglePos;

/* An 8-connected, non-repeating sequence of positions spelling out a word. */
typedef struct {
    BogglePos *positions;
    size_t length;
} BogglePath;

/* Draw weight for one letter, used when generating a random grid. */
typedef struct {
    char letter;
    double weight;
} BoggleLetterFrequency;

/* An L x C grid of letters, stored row-major in a flat array. */
typedef struct {
    int rows;
    int cols;
    char *cells; /* rows * cols entries; cells[row * cols + col] */
} BoggleGrid;

BOGGLE_API BoggleGrid *boggle_grid_create(int rows, int cols);

BOGGLE_API BoggleGrid *boggle_grid_generate_random(
    int rows,
    int cols,
    const BoggleLetterFrequency *frequencies,
    size_t frequency_count
);

BOGGLE_API void boggle_grid_destroy(BoggleGrid *grid);

BOGGLE_API char boggle_grid_at(const BoggleGrid *grid, int row, int col);

BOGGLE_API void boggle_grid_set(BoggleGrid *grid, int row, int col, char letter);

/* Fills out_neighbors with the in-bounds 8-connected neighbors of pos and
 * returns how many were written (at most 8). */
BOGGLE_API int boggle_grid_neighbors(
    const BoggleGrid *grid,
    BogglePos pos,
    BogglePos out_neighbors[8]
);

BOGGLE_API void boggle_path_destroy(BogglePath *path);

#ifdef __cplusplus
}
#endif

#endif /* BOGGLE_GRID_H */
