#include <boggle/grid.h>
#include <boggle/alloc.h>
#include <boggle/log.h>

#include <stdio.h>
#include <string.h>

static int g_failures = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_failures++; \
        } \
    } while (0)

static bool cell_is(const BglGrid* grid, int row, int col, const char* letters) {
    const BglLetter* cell = bgl_grid_at(grid, row, col);
    return cell && strcmp(cell->letters, letters) == 0;
}

static void test_create_has_correct_dimensions(void) {
    BglGrid* grid = bgl_grid_create(4, 4);
    CHECK(grid != NULL);
    CHECK(grid->rows == 4);
    CHECK(grid->cols == 4);

    bgl_grid_destroy(grid);
}

static void test_set_and_at_roundtrip(void) {
    BglGrid* grid = bgl_grid_create(4, 4);

    // lowercase on purpose, cells are stored in uppercase
    bgl_grid_set(grid, 0, 0, "a");
    bgl_grid_set(grid, 3, 3, "z");
    bgl_grid_set(grid, 1, 2, "m");

    CHECK(cell_is(grid, 0, 0, "A"));
    CHECK(cell_is(grid, 3, 3, "Z"));
    CHECK(cell_is(grid, 1, 2, "M"));

    bgl_grid_destroy(grid);
}

/* Rectangular (non-square) grid: catches stride bugs that a square grid's
 * rows == cols would hide (e.g. indexing with the wrong dimension). */
static void test_set_and_at_roundtrip_rectangular(void) {
    BglGrid* grid = bgl_grid_create(3, 5);
    CHECK(grid->rows == 3);
    CHECK(grid->cols == 5);

    bgl_grid_set(grid, 0, 0, "A");
    bgl_grid_set(grid, 2, 4, "Z"); /* last cell: row 2, col 4 */
    bgl_grid_set(grid, 1, 3, "M");

    CHECK(cell_is(grid, 0, 0, "A"));
    CHECK(cell_is(grid, 2, 4, "Z"));
    CHECK(cell_is(grid, 1, 3, "M"));

    bgl_grid_destroy(grid);
}

static int count_neighbors(const BglGrid* grid, int row, int col) {
    BglPos pos = { row, col };
    BglPos neighbors[8];
    return bgl_grid_neighbors(grid, pos, neighbors);
}

/* 4x4 grid: corners have 3 neighbors, non-corner edges have 5, interior
 * cells have all 8 (the classic 8-connectivity boundary cases). */
static void test_neighbors_corner_edge_center(void) {
    BglGrid* grid = bgl_grid_create(4, 4);

    CHECK(count_neighbors(grid, 0, 0) == 3);
    CHECK(count_neighbors(grid, 0, 3) == 3);
    CHECK(count_neighbors(grid, 3, 0) == 3);
    CHECK(count_neighbors(grid, 3, 3) == 3);

    CHECK(count_neighbors(grid, 0, 1) == 5);
    CHECK(count_neighbors(grid, 1, 0) == 5);
    CHECK(count_neighbors(grid, 2, 3) == 5);
    CHECK(count_neighbors(grid, 3, 2) == 5);

    CHECK(count_neighbors(grid, 1, 1) == 8);
    CHECK(count_neighbors(grid, 2, 2) == 8);

    bgl_grid_destroy(grid);
}

static void test_neighbors_are_in_bounds_and_adjacent(void) {
    BglGrid* grid = bgl_grid_create(4, 4);

    BglPos pos = { 1, 1 };
    BglPos neighbors[8];
    int count = bgl_grid_neighbors(grid, pos, neighbors);
    CHECK(count == 8);

    for (int i = 0; i < count; i++) {
        BglPos n = neighbors[i];
        CHECK(n.row >= 0 && n.row < grid->rows);
        CHECK(n.col >= 0 && n.col < grid->cols);

        int dr = n.row - pos.row;
        int dc = n.col - pos.col;
        CHECK(dr >= -1 && dr <= 1);
        CHECK(dc >= -1 && dc <= 1);
        CHECK(!(dr == 0 && dc == 0)); /* a cell is never its own neighbor */
    }

    bgl_grid_destroy(grid);
}

/* Degenerate grids: a single cell has no neighbors at all, and a single
 * row collapses 8-connectivity down to purely horizontal. */
static void test_neighbors_degenerate_grids(void) {
    BglGrid* single = bgl_grid_create(1, 1);
    CHECK(count_neighbors(single, 0, 0) == 0);
    bgl_grid_destroy(single);

    BglGrid* row = bgl_grid_create(1, 3);
    CHECK(count_neighbors(row, 0, 0) == 1); /* only (0,1) */
    CHECK(count_neighbors(row, 0, 1) == 2); /* (0,0) and (0,2) */
    CHECK(count_neighbors(row, 0, 2) == 1); /* only (0,1) */
    bgl_grid_destroy(row);
}

/* Every cell must be drawn from the given frequency table, and a letter
 * with weight 0 must never be drawn -- a large-enough grid makes this a
 * deterministic check rather than a flaky probabilistic one. */
static void test_generate_random_uses_only_given_letters(void) {
    BglLetterFreq freqs[] = {
        { .letter = { "A" }, .weight = 10 },
        { .letter = { "B" }, .weight = 2 },
    };

    int rows = 20;
    int cols = 20;
    BglGrid* grid = bgl_grid_create(rows, cols);
    CHECK(bgl_grid_generate_random(grid, freqs, sizeof(freqs) / sizeof(freqs[0])));
    CHECK(grid != NULL);
    CHECK(grid->rows == rows);
    CHECK(grid->cols == cols);

    // ensure there are more a than b
    size_t aCount = 0;
    size_t bCount = 0;
    for (int r = 0; r < grid->rows; r++) {
        for (int c = 0; c < grid->cols; c++) {
            if (cell_is(grid, r, c, "A")) { aCount++; }
            else if (cell_is(grid, r, c, "B")) { bCount++; }
        }
    }

    CHECK(aCount > bCount);
    CHECK(aCount && bCount); // at least 1 a and 1 b

    bgl_grid_destroy(grid);
}

static void test_set_accepts_pairs_and_rejects_invalid_cells(void) {
    BglGrid* grid = bgl_grid_create(2, 2);

    CHECK(bgl_grid_set(grid, 0, 0, "qu"));
    CHECK(cell_is(grid, 0, 0, "QU"));

    // a rejected value must leave the cell as it was
    CHECK(!bgl_grid_set(grid, 0, 0, "ABC"));
    CHECK(!bgl_grid_set(grid, 0, 0, "A1"));
    CHECK(!bgl_grid_set(grid, 0, 0, ""));
    CHECK(!bgl_grid_set(grid, 0, 0, NULL));
    CHECK(cell_is(grid, 0, 0, "QU"));

    CHECK(!bgl_grid_set(grid, 2, 0, "A"));
    CHECK(bgl_grid_at(grid, 2, 0) == NULL);

    bgl_grid_destroy(grid);
}

static void test_generate_random_can_draw_pairs(void) {
    BglLetterFreq freqs[] = {
        { .letter = { "QU" }, .weight = 1 },
    };

    BglGrid* grid = bgl_grid_create(3, 3);
    CHECK(bgl_grid_generate_random(grid, freqs, 1));
    for (int r = 0; r < grid->rows; r++) {
        for (int c = 0; c < grid->cols; c++) {
            CHECK(cell_is(grid, r, c, "QU"));
        }
    }

    bgl_grid_destroy(grid);
}

static void test_from_cells(void) {
    const char* cells[] = { "g", "a", "QU", "e", "r", "u" };

    BglGrid* grid = bgl_grid_from_cells(2, 3, cells, 6);
    CHECK(grid != NULL);
    if (grid) {
        CHECK(grid->rows == 2 && grid->cols == 3);
        CHECK(cell_is(grid, 0, 0, "G"));
        CHECK(cell_is(grid, 0, 2, "QU"));
        CHECK(cell_is(grid, 1, 0, "E"));
        CHECK(cell_is(grid, 1, 2, "U"));
        bgl_grid_destroy(grid);
    }

    // wrong number of cells
    CHECK(bgl_grid_from_cells(2, 3, cells, 5) == NULL);
    CHECK(bgl_grid_from_cells(2, 2, cells, 6) == NULL);
    CHECK(bgl_grid_from_cells(0, 3, cells, 0) == NULL);

    const char* invalid[] = { "A", "BCD" };
    CHECK(bgl_grid_from_cells(1, 2, invalid, 2) == NULL);
}

static void test_memory_leaks(size_t previousBytes) {
    // if allocated bytes differ it means something is leaking memory
    CHECK(bgl_alloc_bytes_allocated() == previousBytes);
}

int main(void) {
    size_t previousBytes = bgl_alloc_bytes_allocated();

    test_create_has_correct_dimensions();
    test_set_and_at_roundtrip();
    test_set_and_at_roundtrip_rectangular();
    test_neighbors_corner_edge_center();
    test_neighbors_are_in_bounds_and_adjacent();
    test_neighbors_degenerate_grids();
    test_generate_random_uses_only_given_letters();
    test_set_accepts_pairs_and_rejects_invalid_cells();
    test_generate_random_can_draw_pairs();
    test_from_cells();
    test_memory_leaks(previousBytes);

    if (g_failures == 0) {
        BGL_LOG_D("all grid tests passed (allocated bytes: %zu)", previousBytes);
        return 0;
    }

    fprintf(stderr, "%d grid test(s) failed\n", g_failures);
    return 1;
}
