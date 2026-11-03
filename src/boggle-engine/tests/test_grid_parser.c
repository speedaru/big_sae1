#include <boggle/grid_parser.h>

#include <stdio.h>
#include <string.h>

#include <boggle/alloc.h>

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

/* BGL_TEST_FIXTURES_DIR is injected by CMake as an absolute path */
#define FIXTURE(name) BGL_TEST_FIXTURES_DIR "/" name

static void test_nonexistent_file_returns_null(void) {
    BglGrid* grid = bgl_grid_parser_parse(FIXTURE("does_not_exist.txt"));
    CHECK(grid == NULL);
}

static void test_inconsistent_columns_returns_null(void) {
    BglGrid* grid = bgl_grid_parser_parse(FIXTURE("grid_bad_columns.txt"));
    CHECK(grid == NULL);
}

/* Neither of the failure cases above should leave anything allocated behind
 * -- there's no successful BglGrid* handed back for the caller to free. */
static void test_failure_paths_do_not_leak(void) {
    size_t before = bgl_alloc_bytes_allocated();

    BglGrid* g1 = bgl_grid_parser_parse(FIXTURE("does_not_exist.txt"));
    CHECK(g1 == NULL);
    BglGrid* g2 = bgl_grid_parser_parse(FIXTURE("grid_bad_columns.txt"));
    CHECK(g2 == NULL);

    size_t after = bgl_alloc_bytes_allocated();
    CHECK(after == before);
}

/* Comments (#) and blank lines must be skipped, not counted as grid rows. */
static void test_skips_comments_and_blank_lines(void) {
    BglGrid* grid = bgl_grid_parser_parse(FIXTURE("grid_with_comments.txt"));
    CHECK(grid != NULL);
    if (!grid) {
        return;
    }

    CHECK(grid->rows == 4);
    CHECK(grid->cols == 4);

    bgl_grid_destroy(grid);
}

/* CRLF line endings must have the trailing \r trimmed, not treated as part
 * of the row's letters (which would otherwise miscount columns). */
static void test_trims_crlf(void) {
    BglGrid* grid = bgl_grid_parser_parse(FIXTURE("grid_crlf.txt"));
    CHECK(grid != NULL);
    if (!grid) {
        return;
    }

    CHECK(grid->rows == 4);
    CHECK(grid->cols == 4);
    CHECK(cell_is(grid, 0, 0, "E"));
    CHECK(cell_is(grid, 0, 3, "S"));

    bgl_grid_destroy(grid);
}

/* Parses the spec's own example grid (4x4, project_spec.md), and checks
 * the parsed cells match the source file exactly, not just the dimensions. */
static void test_parse_valid_grid(void) {
    BglGrid* grid = bgl_grid_parser_parse(FIXTURE("grid_sample.txt"));
    CHECK(grid != NULL);
    if (!grid) {
        return;
    }

    CHECK(grid->rows == 4);
    CHECK(grid->cols == 4);

    static const char* expected[] = { "EUES", "OINI", "IJEL", "MIAE" };
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            char letters[2] = { expected[row][col], '\0' };
            CHECK(cell_is(grid, row, col, letters));
        }
    }

    bgl_grid_destroy(grid);
}

/* Only meaningful in a Debug build, where test_grid_parser defines
 * BGL_HOOK_ALLOC so BGL_MALLOC/BGL_FREE route through the tracked
 * allocator. In Release this trivially passes (0 == 0). */
static void test_success_does_not_leak(void) {
    size_t before = bgl_alloc_bytes_allocated();

    BglGrid* grid = bgl_grid_parser_parse(FIXTURE("grid_sample.txt"));
    CHECK(grid != NULL);
    if (grid) {
        bgl_grid_destroy(grid);
    }

    size_t after = bgl_alloc_bytes_allocated();
    CHECK(after == before);
}

int main(void) {
    /* failure paths first: these are known-safe (return NULL, no ownership
     * handed to the caller), run them before the success-path tests below,
     * which are expected to crash -- see the accompanying chat message. */
    test_nonexistent_file_returns_null();
    test_inconsistent_columns_returns_null();
    test_failure_paths_do_not_leak();

    test_skips_comments_and_blank_lines();
    test_trims_crlf();
    test_parse_valid_grid();
    test_success_does_not_leak();

    if (g_failures == 0) {
        printf("all grid_parser tests passed\n");
        return 0;
    }

    fprintf(stderr, "%d grid_parser test(s) failed\n", g_failures);
    return 1;
}
