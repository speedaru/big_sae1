#include <boggle/grid.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include <boggle/log.h>
#include <boggle/alloc.h>
#include <boggle/random.h>

static bool grid_valid_pos(const BglGrid* grid, int row, int col) {
    return row >= 0 && row < grid->rows && col >= 0 && col < grid->cols;
}


BglGrid* bgl_grid_create(int rows, int cols) {
    // rows and cols must be >= 1
    if (rows < 1 || cols < 1) {
        BGL_LOG_E("invalid grid dimensions %d x %d must be at least 1 x 1", rows, cols);
        return NULL;
    }

    size_t gridSize = sizeof(BglLetter) * rows * cols;

    // allocate grid
    BglGrid* grid = BGL_MALLOC(sizeof(BglGrid) + gridSize);
    if (!grid) {
        BGL_LOG_E("failed to allocate grid of dimensions %d x %d", rows, cols);
        return NULL;
    }

    // zero out letters array
    memset(&grid->cells, 0, gridSize);

    grid->rows = rows;
    grid->cols = cols;

    BGL_LOG_T("initialized grid of size %d x %d", rows, cols);
    return grid;
}

void bgl_grid_destroy(BglGrid* grid) {
    BGL_FREE(grid);
    BGL_LOG_T("destroyed grid");
}

void bgl_grid_print(BglGrid* grid) {
    for (int i = 0; i < grid->rows; i++) {
        for (int j = 0; j < grid->cols; j++) {
            bgl_log_raw("%s ", grid->cells[i * grid->cols + j].letters);
        }
        bgl_log_raw("\n");
    }
}

void bgl_grid_print_line(const BglGrid* grid) {
    size_t cellCount = (size_t)grid->rows * grid->cols;
    for (size_t i = 0; i < cellCount; i++) {
        const char* fmt = i == 0 ? "%s" : " %s";
        printf(fmt, grid->cells[i].letters);
    }
    printf("\n");
}

BglGrid* bgl_grid_from_cells(int rows, int cols, const char** cells, size_t cell_count) {
    if (rows < 1 || cols < 1 || cell_count != (size_t)rows * cols) {
        BGL_LOG_E("expected %d x %d cells but got %zu", rows, cols, cell_count);
        return NULL;
    }

    BglGrid* grid = bgl_grid_create(rows, cols);
    if (!grid) {
        return NULL;
    }

    for (size_t i = 0; i < cell_count; i++) {
        if (!bgl_grid_set(grid, (int)(i / cols), (int)(i % cols), cells[i])) {
            BGL_LOG_E("invalid cell '%s' at index %zu", cells[i], i);
            bgl_grid_destroy(grid);
            return NULL;
        }
    }

    return grid;
}

bool bgl_grid_generate_random(BglGrid* grid, const BglLetterFreq* frequencies, size_t frequency_count) {
    bool result = false;

    // copy only weights from frequencies for weighted distribution generator
    double* weights = (double*)BGL_MALLOC(sizeof(double) * frequency_count);
    if (!weights) {
        BGL_LOG_E("failed to allocate %zu bytes for weights", sizeof(double) * frequency_count);
        return false;
    }

    for (size_t i = 0; i < frequency_count; i++) {
        weights[i] = (double)frequencies[i].weight;
    }

    BglRandomWD* wd = bgl_random_wd_create(weights, frequency_count);
    if (!wd) {
        BGL_LOG_E("failed to create weighted distribution generator");
        goto cleanup;
    }

    BglRandom random;
    bgl_random_seed_auto(&random);

    // generate random grid
    for (int i = 0; i < grid->rows; i++) {
        for (int j = 0; j < grid->cols; j++) {
            size_t randomIdx = bgl_random_wd_next(wd, &random);
            if (!bgl_grid_set(grid, i, j, frequencies[randomIdx].letter.letters)) {
                bgl_random_wd_destroy(wd);
                goto cleanup;
            }
        }
    }

    result = true;
    BGL_LOG_T("filled grid with random letters (pooled from %zu letters)", frequency_count);

    bgl_random_wd_destroy(wd);
cleanup:
    BGL_FREE(weights);
    return result;
}

const BglLetter* bgl_grid_at(const BglGrid* grid, int row, int col) {
    if (!grid_valid_pos(grid, row, col)) {
        BGL_LOG_W("trying to access grid (at) at (%d, %d) but grid dimensions are %d x %d", row, col, grid->rows, grid->cols);
        return NULL;
    }

    return &grid->cells[row * grid->cols + col];
}

bool bgl_grid_set(BglGrid* grid, int row, int col, const char* letters) {
    if (!grid_valid_pos(grid, row, col)) {
        BGL_LOG_W("trying to access grid (set) at (%d, %d) but grid dimensions are %d x %d", row, col, grid->rows, grid->cols);
        return false;
    }

    size_t len = letters ? strlen(letters) : 0;
    if (len < 1 || len > BGL_LETTER_MAX_LEN) {
        BGL_LOG_W("a cell must hold 1 to %d letters, got '%s'", BGL_LETTER_MAX_LEN, letters ? letters : "(null)");
        return false;
    }

    for (size_t i = 0; i < len; i++) {
        if (!isalpha((unsigned char)letters[i])) {
            BGL_LOG_W("cell '%s' contains a char that is not a letter", letters);
            return false;
        }
    }

    BglLetter* cell = &grid->cells[row * grid->cols + col];
    memset(cell, 0, sizeof(*cell));
    for (size_t i = 0; i < len; i++) {
        cell->letters[i] = (char)toupper((unsigned char)letters[i]);
    }
    return true;
}

int bgl_grid_neighbors(const BglGrid* grid, BglPos pos, BglPos out_neighbors[BGL_GRID_NEIGHBOR_COUNT]) {
    BglPos neighborOffsets[BGL_GRID_NEIGHBOR_COUNT] = {
        { -1, -1 }, { 0, -1 }, { 1, -1 },
        { -1, 0 }, { 1, 0 },
        { -1, 1 }, { 0, 1 }, { 1, 1 },
    };

    int written = 0;
    for (size_t neighborIdx = 0; neighborIdx < BGL_GRID_NEIGHBOR_COUNT; neighborIdx++) {
        BglPos neighbor = neighborOffsets[neighborIdx];
        neighbor.row += pos.row;
        neighbor.col += pos.col;
        if (!grid_valid_pos(grid, neighbor.row, neighbor.col)) {
            // skip neighbors outside of grid
            continue;
        }
        
        out_neighbors[written++] = neighbor;
    }

    return written;
}
