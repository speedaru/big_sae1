#include <boggle/solver.h>
#include <boggle/grid.h>
#include <boggle/dictionary.h>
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

/* BGL_TEST_FIXTURES_DIR is injected by CMake as an absolute path, so this
 * works regardless of the working directory the test is launched from. */
#define FIXTURE(name) BGL_TEST_FIXTURES_DIR "/" name

static bool word_list_contains(const BglWordList* list, const char* word) {
    for (size_t i = 0; i < list->size; i++) {
        if (strncmp(list->items[i].word, word, BGL_PATH_MAX_LENGTH) == 0) {
            return true;
        }
    }
    return false;
}

/* --- BglWordList mechanics (bgl_word_list_create/push_back/destroy) ---- */

static void test_word_list_create_has_zero_size(void) {
    BglWordList* list = bgl_word_list_create(4);
    CHECK(list != NULL);
    CHECK(list->size == 0);
    CHECK(list->capacity == 4);

    bgl_word_list_destroy(list);
    BGL_FREE(list);
}

static void test_word_list_push_back_appends_in_order(void) {
    BglWordList* list = bgl_word_list_create(4);
    CHECK(list != NULL);

    BglFoundWord a = { .word = "alpha", .weight = 1.0, .path = { 0 } };
    BglFoundWord b = { .word = "beta", .weight = 2.0, .path = { 0 } };

    bgl_word_list_push_back(list, &a);
    bgl_word_list_push_back(list, &b);

    CHECK(list->size == 2);
    CHECK(strcmp(list->items[0].word, "alpha") == 0);
    CHECK(list->items[0].weight == 1.0);
    CHECK(strcmp(list->items[1].word, "beta") == 0);
    CHECK(list->items[1].weight == 2.0);

    bgl_word_list_destroy(list);
    BGL_FREE(list);
}

/* Pushing past initial capacity must grow the backing array without
 * losing or corrupting previously pushed items. */
static void test_word_list_push_back_grows_past_capacity(void) {
    BglWordList* list = bgl_word_list_create(2);
    CHECK(list != NULL);

    const char* words[] = { "a", "b", "c", "d", "e" };
    size_t wordCount = sizeof(words) / sizeof(words[0]);
    const size_t wordLen = 1;

    for (size_t i = 0; i < wordCount; i++) {
        BglFoundWord found;
        memset(&found, 0, sizeof(BglFoundWord));

        memcpy(found.word, words[i], wordLen);
        found.weight = (double)i;
        found.path.length = wordLen;
        bgl_word_list_push_back(list, &found);
    }

    CHECK(list->size == wordCount);
    CHECK(list->capacity >= wordCount);
    for (size_t i = 0; i < wordCount; i++) {
        CHECK(strncmp(list->items[i].word, words[i], wordLen) == 0);
        CHECK(list->items[i].weight == (double)i);
    }

    bgl_word_list_destroy(list);
    BGL_FREE(list);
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
    bgl_grid_set(grid, 0, 0, 'e');
    bgl_grid_set(grid, 0, 1, 'u');
    bgl_grid_set(grid, 0, 2, 'e');
    bgl_grid_set(grid, 0, 3, 's');
    bgl_grid_set(grid, 1, 0, 'o');
    bgl_grid_set(grid, 1, 1, 'i');
    bgl_grid_set(grid, 1, 2, 'n');
    bgl_grid_set(grid, 1, 3, 'i');
    bgl_grid_set(grid, 2, 0, 'i');
    bgl_grid_set(grid, 2, 1, 'j');
    bgl_grid_set(grid, 2, 2, 'e');
    bgl_grid_set(grid, 2, 3, 'l');
    bgl_grid_set(grid, 3, 0, 'm');
    bgl_grid_set(grid, 3, 1, 'i');
    bgl_grid_set(grid, 3, 2, 'a');
    bgl_grid_set(grid, 3, 3, 'e');
    return grid;
}

static void test_solve_finds_every_spec_example_word(void) {
    BglGrid* grid = make_spec_grid();
    BglDictionary* dict = bgl_dict_load(FIXTURE("validator_dictionary.txt"));
    CHECK(dict != NULL);

    BglWordList* found = bgl_solve(grid, dict);
    CHECK(found != NULL);

    const char* expected[] = {
        "joie", "joies", "joue", "mie", "miel", "jai", "lien", "liens", "lie"
    };

    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); i++) {
        CHECK(word_list_contains(found, expected[i]));
    }

    bgl_word_list_destroy(found);
    BGL_FREE(found);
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

    BglWordList* found = bgl_solve(grid, dict);
    CHECK(found != NULL);

    CHECK(!word_list_contains(found, "siens"));
    CHECK(!word_list_contains(found, "cot"));
    CHECK(!word_list_contains(found, "car"));
    CHECK(!word_list_contains(found, "cac"));
    CHECK(!word_list_contains(found, "cat"));

    bgl_word_list_destroy(found);
    BGL_FREE(found);
    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
}

/* A grid whose letters can't spell any dictionary word at all must still
 * produce a valid, empty word list -- not a NULL pointer or a crash. */
static void test_solve_on_grid_with_no_matches_returns_empty_list(void) {
    BglGrid* grid = bgl_grid_create(2, 2);
    bgl_grid_set(grid, 0, 0, 'x');
    bgl_grid_set(grid, 0, 1, 'x');
    bgl_grid_set(grid, 1, 0, 'x');
    bgl_grid_set(grid, 1, 1, 'x');

    BglDictionary* dict = bgl_dict_load(FIXTURE("validator_dictionary.txt"));
    CHECK(dict != NULL);

    BglWordList* found = bgl_solve(grid, dict);
    CHECK(found != NULL);
    CHECK(found->size == 0);

    bgl_word_list_destroy(found);
    BGL_FREE(found);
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

    test_word_list_create_has_zero_size();
    test_word_list_push_back_appends_in_order();
    test_solve_finds_every_spec_example_word();
    test_solve_excludes_unreachable_and_invalid_words();
    test_solve_on_grid_with_no_matches_returns_empty_list();
    test_memory_leaks(previousBytes);

    if (g_failures == 0) {
        printf("all solver tests passed\n");
    } else {
        fprintf(stderr, "%d solver test(s) failed\n", g_failures);
    }

    /* run last: currently crashes the process (heap corruption) once the
     * list grows past its initial capacity -- see word_list_grow in
     * src/solver.c, which reallocates to a raw item COUNT instead of
     * count * sizeof(BglFoundWord) bytes. */
    test_word_list_push_back_grows_past_capacity();

    return g_failures == 0 ? 0 : 1;
}
