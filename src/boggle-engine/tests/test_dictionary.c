#include <boggle/dictionary.h>

#include <math.h>
#include <stdio.h>

#include "test_helpers.h"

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
    BglDictionary* dict = open_fixture("dictionary_sample.txt");
    CHECK(dict != NULL);
    bgl_dict_destroy(dict);
}

static int file_exists(const char* path) {
    FILE* file = fopen(path, "rb");
    if (!file) {
        return 0;
    }
    fclose(file);
    return 1;
}

static void test_build_writes_lex(void) {
    remove("build_sample.lex");
    CHECK(bgl_dict_build(FIXTURE("dictionary_sample.txt"), "build_sample.lex"));
    CHECK(file_exists("build_sample.lex"));
}

static void test_build_missing_txt_writes_nothing(void) {
    remove("build_missing.lex");
    CHECK(!bgl_dict_build(FIXTURE("does_not_exist.txt"), "build_missing.lex"));
    CHECK(!file_exists("build_missing.lex"));
}

static void test_load_missing_lex_returns_null(void) {
    CHECK(bgl_dict_load("does_not_exist.lex") == NULL);
}

static void test_contains(void) {
    BglDictionary* dict = open_fixture("dictionary_sample.txt");
    CHECK(dict != NULL);

    CHECK(bgl_dict_contains_cstr(dict, "cat"));
    CHECK(bgl_dict_contains_cstr(dict, "car"));
    CHECK(bgl_dict_contains_cstr(dict, "cats"));
    CHECK(bgl_dict_contains_cstr(dict, "dog"));
    CHECK(!bgl_dict_contains_cstr(dict, "ca"));    /* prefix only, not a word */
    CHECK(!bgl_dict_contains_cstr(dict, "mouse")); /* not in the fixture */

    bgl_dict_destroy(dict);
}

static void test_has_prefix(void) {
    BglDictionary* dict = open_fixture("dictionary_sample.txt");
    CHECK(dict != NULL);

    CHECK(bgl_dict_has_prefix_cstr(dict, "ca"));
    CHECK(bgl_dict_has_prefix_cstr(dict, "cat"));
    CHECK(bgl_dict_has_prefix_cstr(dict, "d"));
    CHECK(!bgl_dict_has_prefix_cstr(dict, "xyz"));

    bgl_dict_destroy(dict);
}

static void test_word_weight(void) {
    BglDictionary* dict = open_fixture("dictionary_sample.txt");
    CHECK(dict != NULL);

    CHECK(double_eq(bgl_dict_word_weight_cstr(dict, "cat"), 2.5));
    CHECK(double_eq(bgl_dict_word_weight_cstr(dict, "dog"), 4.0));
    CHECK(double_eq(bgl_dict_word_weight_cstr(dict, "mouse"), 0.0)); /* not present */

    bgl_dict_destroy(dict);
}

int main(void) {
    test_load_valid_file();
    test_build_writes_lex();
    test_build_missing_txt_writes_nothing();
    test_load_missing_lex_returns_null();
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
