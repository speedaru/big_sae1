#include <boggle/grid.h>

#include <stdio.h>

static int g_failures = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_failures++; \
        } \
    } while (0)

static void test_create_has_correct_dimensions(void) {
    BglGrid* grid = bgl_grid_create(4, 4);
    CHECK(grid != NULL);
    CHECK(grid->rows == 4);
    CHECK(grid->cols == 4);

    bgl_grid_destroy(grid);
}

static void test_set_and_at_roundtrip(void) {
    BglGrid* grid = bgl_grid_create(4, 4);

    bgl_grid_set(grid, 0, 0, 'A');
    bgl_grid_set(grid, 3, 3, 'Z');
    bgl_grid_set(grid, 1, 2, 'M');

    CHECK(bgl_grid_at(grid, 0, 0) == 'A');
    CHECK(bgl_grid_at(grid, 3, 3) == 'Z');
    CHECK(bgl_grid_at(grid, 1, 2) == 'M');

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
    BglLetterFrequency freqs[] = {
        { 'a', 1.0 },
        { 'b', 1.0 },
        { 'c', 0.0 },
    };

    BglGrid* grid = bgl_grid_generate_random(10, 10, freqs, 3);
    CHECK(grid != NULL);
    CHECK(grid->rows == 10);
    CHECK(grid->cols == 10);

    for (int r = 0; r < grid->rows; r++) {
        for (int c = 0; c < grid->cols; c++) {
            char ch = bgl_grid_at(grid, r, c);
            CHECK(ch == 'a' || ch == 'b');
            CHECK(ch != 'c');
        }
    }

    bgl_grid_destroy(grid);
}

static void test_path_destroy_on_empty_path_is_safe(void) {
    BglPath path = { 0 };
    bgl_path_destroy(&path); /* must not crash on a never-allocated path */
}

int main(void) {
    test_create_has_correct_dimensions();
    test_set_and_at_roundtrip();
    test_neighbors_corner_edge_center();
    test_neighbors_are_in_bounds_and_adjacent();
    test_neighbors_degenerate_grids();
    test_generate_random_uses_only_given_letters();
    test_path_destroy_on_empty_path_is_safe();

    if (g_failures == 0) {
        printf("all grid tests passed\n");
        return 0;
    }

    fprintf(stderr, "%d grid test(s) failed\n", g_failures);
    return 1;
}
