#include <boggle/solver.h>
#include <boggle/grid.h>
#include <boggle/dictionary.h>
#include <boggle/alloc.h>
#include <boggle/log.h>

#include <ctype.h>
#include <stdio.h>

#include "test_helpers.h"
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
 * test_vector.c -- this file only tests the solver's own behavior. */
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
    BglDictionary* dict = open_fixture("validator_dictionary.txt");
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
    bgl_dict_close(dict);
    bgl_grid_destroy(grid);
}

/* "siens" would have to reuse the grid's only 's' cell, and "cot"/"car"/
 * "cac" use letters (c, t, r) that don't exist on this grid at all -- none
 * of them should ever show up in the solved word list. */
static void test_solve_excludes_unreachable_and_invalid_words(void) {
    BglGrid* grid = make_spec_grid();
    BglDictionary* dict = open_fixture("validator_dictionary.txt");
    CHECK(dict != NULL);

    BglVector found = bgl_solve(grid, dict, 1);
    CHECK(bgl_vec_valid(&found));

    CHECK(!found_words_contains(&found, "siens"));
    CHECK(!found_words_contains(&found, "cot"));
    CHECK(!found_words_contains(&found, "car"));
    CHECK(!found_words_contains(&found, "cac"));
    CHECK(!found_words_contains(&found, "cat"));

    bgl_vec_destroy(&found);
    bgl_dict_close(dict);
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

    BglDictionary* dict = open_fixture("validator_dictionary.txt");
    CHECK(dict != NULL);

    BglVector found = bgl_solve(grid, dict, 1);
    CHECK(bgl_vec_valid(&found));
    CHECK(found.size == 0);

    bgl_vec_destroy(&found);
    bgl_dict_close(dict);
    bgl_grid_destroy(grid);
}

/* QU A / I X: "quai" and "qui" are found with their 4 and 3 letters, a QU cell is one path step */
static void test_solve_with_qu_cell(void) {
    BglGrid* grid = bgl_grid_create(2, 2);
    bgl_grid_set(grid, 0, 0, "QU");
    bgl_grid_set(grid, 0, 1, "A");
    bgl_grid_set(grid, 1, 0, "I");
    bgl_grid_set(grid, 1, 1, "X");

    BglDictionary* dict = open_fixture("qu_dictionary.txt");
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
    bgl_dict_close(dict);
    bgl_grid_destroy(grid);
}

/* --- helpers for the tests below ----------------------------------------- */

static BglGrid* make_grid(int rows, int cols, const char** cells) {
    BglGrid* grid = bgl_grid_create(rows, cols);
    for (int i = 0; i < rows * cols; i++) {
        bgl_grid_set(grid, i / cols, i % cols, cells[i]);
    }
    return grid;
}

static size_t found_words_count(const BglVector* words, const char* word) {
    size_t count = 0;
    for (size_t i = 0; i < words->size; i++) {
        const BglFoundWord* fw = (const BglFoundWord*)bgl_vec_at(words, i);
        if (strcmp(fw->word, word) == 0) {
            count++;
        }
    }
    return count;
}

typedef struct {
    const BglGrid* grid;
    size_t stopAfter; /* stop the search after this many words, 0 = never */
    size_t calls;
    size_t inconsistent; /* words whose path doesn't spell them */
} CheckContext;

/* the path of a reported word must spell it, on distinct cells */
static bool check_word_callback(const BglFoundWord* word, void* userData) {
    CheckContext* ctx = userData;
    ctx->calls++;

    char text[BGL_WORD_MAX_LEN + 1] = { 0 };
    size_t length = 0;
    bool consistent = word->path.length > 0;

    for (size_t i = 0; consistent && i < word->path.length; i++) {
        const BglPos pos = word->path.positions[i];
        const BglLetter* cell = bgl_grid_at(ctx->grid, pos.row, pos.col);
        if (!cell || length + strlen(cell->letters) > BGL_WORD_MAX_LEN) {
            consistent = false;
            break;
        }
        strcpy(text + length, cell->letters);
        length += strlen(cell->letters);

        for (size_t j = 0; j < i; j++) {
            if (word->path.positions[j].row == pos.row && word->path.positions[j].col == pos.col) {
                consistent = false;
            }
        }
    }

    if (!consistent || strcmp(text, word->word) != 0) {
        ctx->inconsistent++;
    }

    return ctx->stopAfter == 0 || ctx->calls < ctx->stopAfter;
}

/* --- minimum length ------------------------------------------------------- */

static void test_solve_min_length_filters_short_words(void) {
    BglGrid* grid = make_spec_grid();
    BglDictionary* dict = open_fixture("validator_dictionary.txt");
    CHECK(dict != NULL);

    BglVector four = bgl_solve(grid, dict, 4);
    CHECK(bgl_vec_valid(&four));
    CHECK(four.size == 6);
    CHECK(found_words_contains(&four, "joie"));
    CHECK(found_words_contains(&four, "miel"));
    CHECK(found_words_contains(&four, "liens"));
    CHECK(!found_words_contains(&four, "mie"));
    CHECK(!found_words_contains(&four, "jai"));
    CHECK(!found_words_contains(&four, "lie"));
    bgl_vec_destroy(&four);

    BglVector five = bgl_solve(grid, dict, 5);
    CHECK(bgl_vec_valid(&five));
    CHECK(five.size == 2);
    CHECK(found_words_contains(&five, "joies"));
    CHECK(found_words_contains(&five, "liens"));
    bgl_vec_destroy(&five);

    BglVector six = bgl_solve(grid, dict, 6);
    CHECK(bgl_vec_valid(&six));
    CHECK(six.size == 0);
    bgl_vec_destroy(&six);

    bgl_dict_close(dict);
    bgl_grid_destroy(grid);
}

/* --- deduplication -------------------------------------------------------- */

/* "lie" is spelled by two paths on the spec grid (l, i, then the e above or below the i) */
static void test_solve_reports_a_word_once_even_with_several_paths(void) {
    BglGrid* grid = make_spec_grid();
    BglDictionary* dict = open_fixture("validator_dictionary.txt");
    CHECK(dict != NULL);

    BglVector found = bgl_solve(grid, dict, 1);
    CHECK(bgl_vec_valid(&found));

    CHECK(found_words_count(&found, "LIE") == 1);
    CHECK(found.size == 9);
    for (size_t i = 0; i < found.size; i++) {
        const BglFoundWord* fw = (const BglFoundWord*)bgl_vec_at(&found, i);
        CHECK(found_words_count(&found, fw->word) == 1);
    }

    bgl_vec_destroy(&found);
    bgl_dict_close(dict);
    bgl_grid_destroy(grid);
}

/* --- grid shapes ---------------------------------------------------------- */

/* m i e / x l x and its transposition: rows != cols in both directions */
static void test_solve_on_non_square_grids(void) {
    const char* wide[] = { "m", "i", "e", "x", "l", "x" };
    const char* tall[] = { "m", "x", "i", "l", "e", "x" };
    BglDictionary* dict = open_fixture("validator_dictionary.txt");
    CHECK(dict != NULL);

    BglGrid* wideGrid = make_grid(2, 3, wide);
    BglVector found = bgl_solve(wideGrid, dict, 1);
    CHECK(bgl_vec_valid(&found));
    CHECK(found.size == 3);
    CHECK(found_words_contains(&found, "mie"));
    CHECK(found_words_contains(&found, "miel"));
    CHECK(found_words_contains(&found, "lie"));
    bgl_vec_destroy(&found);
    bgl_grid_destroy(wideGrid);

    BglGrid* tallGrid = make_grid(3, 2, tall);
    found = bgl_solve(tallGrid, dict, 1);
    CHECK(bgl_vec_valid(&found));
    CHECK(found.size == 3);
    CHECK(found_words_contains(&found, "mie"));
    CHECK(found_words_contains(&found, "miel"));
    CHECK(found_words_contains(&found, "lie"));
    bgl_vec_destroy(&found);
    bgl_grid_destroy(tallGrid);

    bgl_dict_close(dict);
}

/* --- the shared prefix buffer --------------------------------------------- */

static void test_solve_for_each_paths_spell_the_words(void) {
    BglGrid* grid = make_spec_grid();
    BglDictionary* dict = open_fixture("validator_dictionary.txt");
    CHECK(dict != NULL);

    CheckContext ctx = { .grid = grid };
    CHECK(bgl_solve_for_each(grid, dict, 1, check_word_callback, &ctx));
    CHECK(ctx.calls == 9);
    CHECK(ctx.inconsistent == 0);

    bgl_dict_close(dict);
    bgl_grid_destroy(grid);
}

static void test_solve_for_each_paths_spell_the_words_with_qu_cell(void) {
    const char* cells[] = { "QU", "A", "I", "X" };
    BglGrid* grid = make_grid(2, 2, cells);
    BglDictionary* dict = open_fixture("qu_dictionary.txt");
    CHECK(dict != NULL);

    CheckContext ctx = { .grid = grid };
    CHECK(bgl_solve_for_each(grid, dict, 1, check_word_callback, &ctx));
    CHECK(ctx.calls == 2); /* quai, qui */
    CHECK(ctx.inconsistent == 0);

    bgl_dict_close(dict);
    bgl_grid_destroy(grid);
}

/* solving twice gives the same words: nothing is left over in the shared state */
static void test_solve_twice_gives_the_same_words(void) {
    BglGrid* grid = make_spec_grid();
    BglDictionary* dict = open_fixture("validator_dictionary.txt");
    CHECK(dict != NULL);

    BglVector first = bgl_solve(grid, dict, 1);
    BglVector second = bgl_solve(grid, dict, 1);
    CHECK(bgl_vec_valid(&first));
    CHECK(bgl_vec_valid(&second));
    CHECK(first.size == second.size);
    for (size_t i = 0; i < first.size && i < second.size; i++) {
        const BglFoundWord* a = (const BglFoundWord*)bgl_vec_at(&first, i);
        const BglFoundWord* b = (const BglFoundWord*)bgl_vec_at(&second, i);
        CHECK(strcmp(a->word, b->word) == 0);
    }

    bgl_vec_destroy(&first);
    bgl_vec_destroy(&second);
    bgl_dict_close(dict);
    bgl_grid_destroy(grid);
}

/* --- weight --------------------------------------------------------------- */

static void test_solve_reports_the_dictionary_weight(void) {
    BglGrid* grid = make_spec_grid();
    BglDictionary* dict = open_fixture("validator_dictionary.txt");
    CHECK(dict != NULL);

    BglVector found = bgl_solve(grid, dict, 1);
    CHECK(bgl_vec_valid(&found));

    for (size_t i = 0; i < found.size; i++) {
        const BglFoundWord* fw = (const BglFoundWord*)bgl_vec_at(&found, i);
        if (strcmp(fw->word, "JOIE") == 0) {
            CHECK(fw->weight == 2.0);
        } else if (strcmp(fw->word, "JOUE") == 0) {
            CHECK(fw->weight == 1.0);
        }
    }
    CHECK(found_words_count(&found, "JOIE") == 1);
    CHECK(found_words_count(&found, "JOUE") == 1);

    bgl_vec_destroy(&found);
    bgl_dict_close(dict);
    bgl_grid_destroy(grid);
}

/* --- early stop ------------------------------------------------------------ */

static void test_solve_for_each_stops_when_callback_returns_false(void) {
    BglGrid* grid = make_spec_grid();
    BglDictionary* dict = open_fixture("validator_dictionary.txt");
    CHECK(dict != NULL);

    CheckContext ctx = { .grid = grid, .stopAfter = 1 };
    CHECK(bgl_solve_for_each(grid, dict, 1, check_word_callback, &ctx)); /* stopping is not an error */
    CHECK(ctx.calls == 1);
    CHECK(ctx.inconsistent == 0);

    ctx = (CheckContext){ .grid = grid, .stopAfter = 4 };
    CHECK(bgl_solve_for_each(grid, dict, 1, check_word_callback, &ctx));
    CHECK(ctx.calls == 4);

    bgl_dict_close(dict);
    bgl_grid_destroy(grid);
}

/* --- path length limit ----------------------------------------------------- */

/* 1 x 40 grid of "A": a 32 letter word fits the maximum path length, a 33 letter one doesn't */
static void test_solve_respects_the_path_length_limit(void) {
    const char* cells[40];
    for (size_t i = 0; i < 40; i++) {
        cells[i] = "A";
    }
    BglGrid* grid = make_grid(1, 40, cells);
    BglDictionary* dict = open_fixture("long_words_dictionary.txt");
    CHECK(dict != NULL);

    BglVector found = bgl_solve(grid, dict, 1);
    CHECK(bgl_vec_valid(&found));
    CHECK(found.size == 1);
    if (found.size == 1) {
        const BglFoundWord* fw = (const BglFoundWord*)bgl_vec_at(&found, 0);
        CHECK(strlen(fw->word) == BGL_PATH_MAX_LENGTH);
        CHECK(fw->path.length == BGL_PATH_MAX_LENGTH);
    }

    bgl_vec_destroy(&found);
    bgl_dict_close(dict);
    bgl_grid_destroy(grid);
}

/* --- invalid arguments ----------------------------------------------------- */

static void test_solve_rejects_invalid_arguments(void) {
    BglGrid* grid = make_spec_grid();
    BglDictionary* dict = open_fixture("validator_dictionary.txt");
    CHECK(dict != NULL);
    CheckContext ctx = { .grid = grid };

    bgl_log_pause(); /* the solver logs an error for each of these */
    CHECK(!bgl_solve_for_each(NULL, dict, 1, check_word_callback, &ctx));
    CHECK(!bgl_solve_for_each(grid, NULL, 1, check_word_callback, &ctx));
    CHECK(!bgl_solve_for_each(grid, dict, 1, NULL, &ctx));

    BglVector found = bgl_solve(NULL, dict, 1);
    CHECK(!bgl_vec_valid(&found));
    bgl_log_unpause();
    CHECK(ctx.calls == 0);

    bgl_dict_close(dict);
    bgl_grid_destroy(grid);
}

/* --- corrupted dictionary -------------------------------------------------- */

// the grid has an l, so the solver reads the corrupted L cell and must stop with an error
static void test_solve_fails_on_a_corrupted_cell(BglDictMode mode) {
    CHECK(write_corrupted_fixture("validator_dictionary.txt", "corrupted_validator.lex", 'L', corrupt_letter));

    BglDictionary* dict = bgl_dict_open("corrupted_validator.lex", mode);
    CHECK(dict != NULL);
    if (!dict) {
        return;
    }

    BglGrid* grid = make_spec_grid();
    CheckContext ctx = { .grid = grid };

    bgl_log_pause();
    CHECK(!bgl_solve_for_each(grid, dict, 1, check_word_callback, &ctx));
    BglVector found = bgl_solve(grid, dict, 1);
    CHECK(!bgl_vec_valid(&found));
    bgl_log_unpause();

    bgl_dict_close(dict);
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
    test_solve_min_length_filters_short_words();
    test_solve_reports_a_word_once_even_with_several_paths();
    test_solve_on_non_square_grids();
    test_solve_for_each_paths_spell_the_words();
    test_solve_for_each_paths_spell_the_words_with_qu_cell();
    test_solve_twice_gives_the_same_words();
    test_solve_reports_the_dictionary_weight();
    test_solve_for_each_stops_when_callback_returns_false();
    test_solve_respects_the_path_length_limit();
    test_solve_rejects_invalid_arguments();
    test_solve_fails_on_a_corrupted_cell(BGL_DICT_ON_DISK);
    test_solve_fails_on_a_corrupted_cell(BGL_DICT_IN_MEMORY);
    test_memory_leaks(previousBytes);

    if (g_failures == 0) {
        printf("all solver tests passed\n");
    } else {
        fprintf(stderr, "%d solver test(s) failed\n", g_failures);
    }

    return g_failures == 0 ? 0 : 1;
}
