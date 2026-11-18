#include <boggle/solver.h>
#include <boggle/grid.h>
#include <boggle/dictionary.h>
#include <boggle/alloc.h>
#include <boggle/log.h>

#include <ctype.h>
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

/* BGL_TEST_FIXTURES_DIR is injected by CMake as an absolute path, so this
 * works regardless of the working directory the test is launched from. */
#define FIXTURE(name) BGL_TEST_FIXTURES_DIR "/" name

/* BglVector mechanics (create/push_back/grow) are covered generically by
 * test_vector.c -- this file only tests bgl_solve's own behavior. */
static bool found_words_contains(const BglVector* words, const char* word) {
    // found words are uppercase, the expected ones are written in lowercase
    char upper[BGL_WORD_MAX_LEN + 1] = { 0 };
    for (size_t i = 0; word[i] && i < BGL_WORD_MAX_LEN; i++) {
        upper[i] = (char)toupper((unsigned char)word[i]);
    }

    for (size_t i = 0; i < words->size; i++) {
        const BglFoundWord* fw = (const BglFoundWord*)bgl_vec_at(words, i);
        if (strcmp(fw->word, upper) == 0) {
            return true;
        }
    }
    return false;
}

/* --- bgl_solve ----------------------------------------------------------
 * Reuses the exact 4x4 example grid from the project subject (also used
 * by test_validator.c):
 *   e u e s
 *   o i n i
 *   i j e l
 *   m i a e
 * Accepted per the subject: joie, joies, joue, mie, miel, jai, lien,
 * liens, lie. Rejected: siens (would have to reuse the starting 's'
 * cell). "cat"/"cot"/"car"/"cac" also live in the fixture dictionary but
 * use letters not present on this grid, so they can never be found here.
 */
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

static void test_solve_finds_every_spec_example_word(void) {
    BglGrid* grid = make_spec_grid();
    BglDictionary* dict = bgl_dict_load(FIXTURE("validator_dictionary.txt"));
    CHECK(dict != NULL);

    BglVector found = bgl_solve(grid, dict, 1);
    CHECK(bgl_vec_valid(&found));

    const char* expected[] = {
        "joie", "joies", "joue", "mie", "miel", "jai", "lien", "liens", "lie"
    };

    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); i++) {
        CHECK(found_words_contains(&found, expected[i]));
    }

    bgl_vec_destroy(&found);
    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

/* "siens" would have to reuse the grid's only 's' cell, and "cot"/"car"/
 * "cac" use letters (c, t, r) that don't exist on this grid at all -- none
 * of them should ever show up in the solved word list. */
static void test_solve_excludes_unreachable_and_invalid_words(void) {
    BglGrid* grid = make_spec_grid();
    BglDictionary* dict = bgl_dict_load(FIXTURE("validator_dictionary.txt"));
    CHECK(dict != NULL);

    BglVector found = bgl_solve(grid, dict, 1);
    CHECK(bgl_vec_valid(&found));

    CHECK(!found_words_contains(&found, "siens"));
    CHECK(!found_words_contains(&found, "cot"));
    CHECK(!found_words_contains(&found, "car"));
    CHECK(!found_words_contains(&found, "cac"));
    CHECK(!found_words_contains(&found, "cat"));

    bgl_vec_destroy(&found);
    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

/* A grid whose letters can't spell any dictionary word at all must still
 * produce a valid, empty word list -- not a NULL pointer or a crash. */
static void test_solve_on_grid_with_no_matches_returns_empty_list(void) {
    BglGrid* grid = bgl_grid_create(2, 2);
    bgl_grid_set(grid, 0, 0, "x");
    bgl_grid_set(grid, 0, 1, "x");
    bgl_grid_set(grid, 1, 0, "x");
    bgl_grid_set(grid, 1, 1, "x");

    BglDictionary* dict = bgl_dict_load(FIXTURE("validator_dictionary.txt"));
    CHECK(dict != NULL);

    BglVector found = bgl_solve(grid, dict, 1);
    CHECK(bgl_vec_valid(&found));
    CHECK(found.size == 0);

    bgl_vec_destroy(&found);
    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

/* QU A / I X: "quai" and "qui" are found with their 4 and 3 letters, a QU cell is one path step */
static void test_solve_with_qu_cell(void) {
    BglGrid* grid = bgl_grid_create(2, 2);
    bgl_grid_set(grid, 0, 0, "QU");
    bgl_grid_set(grid, 0, 1, "A");
    bgl_grid_set(grid, 1, 0, "I");
    bgl_grid_set(grid, 1, 1, "X");

    BglDictionary* dict = bgl_dict_load(FIXTURE("qu_dictionary.txt"));
    CHECK(dict != NULL);

    BglVector found = bgl_solve(grid, dict, 1);
    CHECK(bgl_vec_valid(&found));

    CHECK(found_words_contains(&found, "quai"));
    CHECK(found_words_contains(&found, "qui"));
    CHECK(!found_words_contains(&found, "que"));
    CHECK(!found_words_contains(&found, "qai"));

    for (size_t i = 0; i < found.size; i++) {
        const BglFoundWord* fw = (const BglFoundWord*)bgl_vec_at(&found, i);
        if (strcmp(fw->word, "QUAI") == 0) {
            CHECK(fw->path.length == 3);
        }
    }

    bgl_vec_destroy(&found);
    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

static void test_memory_leaks(size_t previousBytes) {
    /* if allocated bytes differ it means something is leaking memory */
    CHECK(bgl_alloc_bytes_allocated() == previousBytes);
}

int main(void) {
    /* unbuffered so results are visible even if a later test crashes the process */
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    size_t previousBytes = bgl_alloc_bytes_allocated();

    test_solve_finds_every_spec_example_word();
    test_solve_excludes_unreachable_and_invalid_words();
    test_solve_on_grid_with_no_matches_returns_empty_list();
    test_solve_with_qu_cell();
    test_memory_leaks(previousBytes);

    if (g_failures == 0) {
        printf("all solver tests passed\n");
    } else {
        fprintf(stderr, "%d solver test(s) failed\n", g_failures);
    }

    return g_failures == 0 ? 0 : 1;
}
