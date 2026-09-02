#include <boggle/dictionary.h>

#include <math.h>
#include <stdio.h>

static int g_failures = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_failures++; \
        } \
    } while (0)

static int double_eq(double a, double b) {
    return fabs(a - b) < 1e-9;
}

/* BGL_TEST_FIXTURES_DIR is injected by CMake as an absolute path, so this
 * works regardless of the working directory the test is launched from. */
#define FIXTURE(name) BGL_TEST_FIXTURES_DIR "/" name

static void test_load_valid_file(void) {
    BglDictionary* dict = bgl_dictionary_load(FIXTURE("dictionary_sample.txt"));
    CHECK(dict != NULL);
    bgl_dictionary_destroy(dict);
}

/* Assumed contract: load() returns NULL rather than crashing when the
 * file can't be opened. Not documented in dictionary.h yet -- worth
 * pinning down explicitly there once bgl_dictionary_load is written. */
static void test_load_missing_file_returns_null(void) {
    BglDictionary* dict = bgl_dictionary_load(FIXTURE("does_not_exist.txt"));
    CHECK(dict == NULL);
}

static void test_contains(void) {
    BglDictionary* dict = bgl_dictionary_load(FIXTURE("dictionary_sample.txt"));
    CHECK(dict != NULL);

    CHECK(bgl_dictionary_contains(dict, "cat"));
    CHECK(bgl_dictionary_contains(dict, "car"));
    CHECK(bgl_dictionary_contains(dict, "cats"));
    CHECK(bgl_dictionary_contains(dict, "dog"));
    CHECK(!bgl_dictionary_contains(dict, "ca"));    /* prefix only, not a word */
    CHECK(!bgl_dictionary_contains(dict, "mouse")); /* not in the fixture */

    bgl_dictionary_destroy(dict);
}

static void test_has_prefix(void) {
    BglDictionary* dict = bgl_dictionary_load(FIXTURE("dictionary_sample.txt"));
    CHECK(dict != NULL);

    CHECK(bgl_dictionary_has_prefix(dict, "ca"));
    CHECK(bgl_dictionary_has_prefix(dict, "cat"));
    CHECK(bgl_dictionary_has_prefix(dict, "d"));
    CHECK(!bgl_dictionary_has_prefix(dict, "xyz"));

    bgl_dictionary_destroy(dict);
}

static void test_word_weight(void) {
    BglDictionary* dict = bgl_dictionary_load(FIXTURE("dictionary_sample.txt"));
    CHECK(dict != NULL);

    CHECK(double_eq(bgl_dictionary_word_weight(dict, "cat"), 2.5));
    CHECK(double_eq(bgl_dictionary_word_weight(dict, "dog"), 4.0));
    CHECK(double_eq(bgl_dictionary_word_weight(dict, "mouse"), 0.0)); /* not present */

    bgl_dictionary_destroy(dict);
}

int main(void) {
    test_load_valid_file();
    test_load_missing_file_returns_null();
    test_contains();
    test_has_prefix();
    test_word_weight();

    if (g_failures == 0) {
        printf("all dictionary tests passed\n");
        return 0;
    }

    fprintf(stderr, "%d dictionary test(s) failed\n", g_failures);
    return 1;
}
