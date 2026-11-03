#include <boggle/validator.h>
#include <boggle/grid.h>
#include <boggle/dictionary.h>
#include <boggle/alloc.h>

#include <stdio.h>

static int g_failures = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_failures++; \
        } \
    } while (0)

/* BGL_TEST_FIXTURES_DIR is injected by CMake as an absolute path, so this
 * works regardless of the working directory the test is launched from. */
#define FIXTURE(name) BGL_TEST_FIXTURES_DIR "/" name

/* Small 3x3 grid used for the simple, unambiguous cases:
 *   c a t
 *   x x x
 *   x x r
 * "cat" has exactly one straightforward path. "cot" uses a letter ('o')
 * that doesn't exist anywhere on the grid. "car" has every letter present
 * but 'r' is not adjacent to 'a', so no path connects them. "cac" reuses
 * the single 'c' cell, which must be rejected. */
static BglGrid* make_small_grid(void) {
    BglGrid* grid = bgl_grid_create(3, 3);
    bgl_grid_set(grid, 0, 0, "c");
    bgl_grid_set(grid, 0, 1, "a");
    bgl_grid_set(grid, 0, 2, "t");
    bgl_grid_set(grid, 1, 0, "x");
    bgl_grid_set(grid, 1, 1, "x");
    bgl_grid_set(grid, 1, 2, "x");
    bgl_grid_set(grid, 2, 0, "x");
    bgl_grid_set(grid, 2, 1, "x");
    bgl_grid_set(grid, 2, 2, "r");
    return grid;
}

/* The exact 4x4 example grid from the project subject:
 *   e u e s
 *   o i n i
 *   i j e l
 *   m i a e
 * Accepted per the subject: joie, joies, joue, mie, miel, jai, lien,
 * liens, lie. Rejected: siens (the only path spelling it out would have
 * to reuse the starting 's' cell). */
static BglGrid* make_spec_grid(void) {
    BglGrid* grid = bgl_grid_create(4, 4);
    bgl_grid_set(grid, 0, 0, "e");
    bgl_grid_set(grid, 0, 1, "u");
    bgl_grid_set(grid, 0, 2, "e");
    bgl_grid_set(grid, 0, 3, "s");
    bgl_grid_set(grid, 1, 0, "o");
    bgl_grid_set(grid, 1, 1, "i");
    bgl_grid_set(grid, 1, 2, "n");
    bgl_grid_set(grid, 1, 3, "i");
    bgl_grid_set(grid, 2, 0, "i");
    bgl_grid_set(grid, 2, 1, "j");
    bgl_grid_set(grid, 2, 2, "e");
    bgl_grid_set(grid, 2, 3, "l");
    bgl_grid_set(grid, 3, 0, "m");
    bgl_grid_set(grid, 3, 1, "i");
    bgl_grid_set(grid, 3, 2, "a");
    bgl_grid_set(grid, 3, 3, "e");
    return grid;
}

static void test_word_not_in_dictionary_is_rejected(void) {
    BglGrid* grid = make_small_grid();
    BglDictionary* dict = bgl_dict_load(FIXTURE("validator_dictionary.txt"));
    CHECK(dict != NULL);

    /* "dog" is neither in the dictionary nor on the grid. */
    CHECK(!bgl_validate_word(grid, dict, "dog", NULL));

    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

static void test_word_letter_missing_from_grid_is_rejected(void) {
    BglGrid* grid = make_small_grid();
    BglDictionary* dict = bgl_dict_load(FIXTURE("validator_dictionary.txt"));
    CHECK(dict != NULL);

    /* "cot" is in the dictionary, but the grid has no 'o' at all. */
    CHECK(!bgl_validate_word(grid, dict, "cot", NULL));

    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

static void test_word_letters_present_but_not_adjacent_is_rejected(void) {
    BglGrid* grid = make_small_grid();
    BglDictionary* dict = bgl_dict_load(FIXTURE("validator_dictionary.txt"));
    CHECK(dict != NULL);

    /* "car" is in the dictionary and every letter exists on the grid,
     * but 'r' (bottom-right corner) is not adjacent to 'a'. */
    CHECK(!bgl_validate_word(grid, dict, "car", NULL));

    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

static void test_valid_word_is_accepted_with_correct_path(void) {
    BglGrid* grid = make_small_grid();
    BglDictionary* dict = bgl_dict_load(FIXTURE("validator_dictionary.txt"));
    CHECK(dict != NULL);

    BglPath path;
    CHECK(bgl_validate_word(grid, dict, "cat", &path));

    CHECK(path.length == 3);
    CHECK(path.positions[0].row == 0 && path.positions[0].col == 0); /* c */
    CHECK(path.positions[1].row == 0 && path.positions[1].col == 1); /* a */
    CHECK(path.positions[2].row == 0 && path.positions[2].col == 2); /* t */

    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

/* Every cell may only be used once per word (project subject, rule 2).
 * "cac" is in the dictionary and 'a' is adjacent to the only 'c' cell,
 * but spelling it out would require reusing that same 'c' cell twice,
 * so it must be rejected. */
static void test_no_repeat_cell_in_path(void) {
    BglGrid* grid = make_small_grid();
    BglDictionary* dict = bgl_dict_load(FIXTURE("validator_dictionary.txt"));
    CHECK(dict != NULL);

    CHECK(!bgl_validate_word(grid, dict, "cac", NULL));

    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

/* Words the project subject explicitly calls out as valid on its example
 * grid. "joie" in particular requires backtracking: greedily picking the
 * first matching neighbor at each step leads to a dead end even though a
 * valid path exists via a different choice of 'i'. */
static void test_spec_example_accepted_words(void) {
    BglGrid* grid = make_spec_grid();
    BglDictionary* dict = bgl_dict_load(FIXTURE("validator_dictionary.txt"));
    CHECK(dict != NULL);

    CHECK(bgl_validate_word(grid, dict, "joie", NULL));
    CHECK(bgl_validate_word(grid, dict, "joies", NULL));
    CHECK(bgl_validate_word(grid, dict, "joue", NULL));
    CHECK(bgl_validate_word(grid, dict, "mie", NULL));
    CHECK(bgl_validate_word(grid, dict, "miel", NULL));
    CHECK(bgl_validate_word(grid, dict, "jai", NULL));
    CHECK(bgl_validate_word(grid, dict, "lien", NULL));
    CHECK(bgl_validate_word(grid, dict, "liens", NULL));
    CHECK(bgl_validate_word(grid, dict, "lie", NULL));

    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

/* The project subject's own rejected example: after s -> i -> e -> n, the
 * only cell adjacent to n that spells the second 's' is the starting 's'
 * cell itself, which is already used. */
static void test_spec_example_rejected_word(void) {
    BglGrid* grid = make_spec_grid();
    BglDictionary* dict = bgl_dict_load(FIXTURE("validator_dictionary.txt"));
    CHECK(dict != NULL);

    CHECK(!bgl_validate_word(grid, dict, "siens", NULL));

    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

/*   QU A
 *   I  X
 * a QU cell spells two letters of the word but is a single step of the path */
static BglGrid* make_qu_grid(void) {
    BglGrid* grid = bgl_grid_create(2, 2);
    bgl_grid_set(grid, 0, 0, "QU");
    bgl_grid_set(grid, 0, 1, "A");
    bgl_grid_set(grid, 1, 0, "I");
    bgl_grid_set(grid, 1, 1, "X");
    return grid;
}

static void test_qu_cell_counts_as_one_step(void) {
    BglGrid* grid = make_qu_grid();
    BglDictionary* dict = bgl_dict_load(FIXTURE("qu_dictionary.txt"));
    CHECK(dict != NULL);

    BglPath path;
    CHECK(bgl_validate_word(grid, dict, "QUAI", &path));
    CHECK(path.length == 3);
    CHECK(path.positions[0].row == 0 && path.positions[0].col == 0); /* QU */
    CHECK(path.positions[1].row == 0 && path.positions[1].col == 1); /* A */
    CHECK(path.positions[2].row == 1 && path.positions[2].col == 0); /* I */

    CHECK(bgl_validate_word(grid, dict, "qui", NULL));

    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

/* "que" has no E on the grid, "qai" would need a lone Q */
static void test_qu_cell_is_never_a_lone_q(void) {
    BglGrid* grid = make_qu_grid();
    BglDictionary* dict = bgl_dict_load(FIXTURE("qu_dictionary.txt"));
    CHECK(dict != NULL);

    CHECK(!bgl_validate_word(grid, dict, "QUE", NULL));
    CHECK(!bgl_validate_word(grid, dict, "QAI", NULL));

    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

static void test_memory_leaks(size_t previousBytes) {
    CHECK(bgl_alloc_bytes_allocated() == previousBytes);
}

/* Documented contract (validator.h): out_path may be NULL when the caller
 * doesn't need the path back. Kept last since a violation of that
 * contract crashes the process instead of failing a CHECK. */
static void test_null_out_path_does_not_crash(void) {
    BglGrid* grid = make_small_grid();
    BglDictionary* dict = bgl_dict_load(FIXTURE("validator_dictionary.txt"));
    CHECK(dict != NULL);

    CHECK(bgl_validate_word(grid, dict, "cat", NULL));

    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

int main(void) {
    size_t previousBytes = bgl_alloc_bytes_allocated();

    test_word_not_in_dictionary_is_rejected();
    test_word_letter_missing_from_grid_is_rejected();
    test_word_letters_present_but_not_adjacent_is_rejected();
    test_valid_word_is_accepted_with_correct_path();
    test_no_repeat_cell_in_path();
    test_spec_example_accepted_words();
    test_spec_example_rejected_word();
    test_qu_cell_counts_as_one_step();
    test_qu_cell_is_never_a_lone_q();
    test_memory_leaks(previousBytes);

    if (g_failures == 0) {
        printf("all validator tests passed\n");
    } else {
        fprintf(stderr, "%d validator test(s) failed\n", g_failures);
    }

    /* run last: documented to be safe, but may crash the process if not */
    test_null_out_path_does_not_crash();

    return g_failures == 0 ? 0 : 1;
}
