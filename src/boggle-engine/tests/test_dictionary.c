#include <boggle/dictionary.h>

#include <math.h>
#include <stdio.h>

#include <boggle/log.h>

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
    bgl_dict_close(dict);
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

static void test_open_missing_lex_returns_null(void) {
    CHECK(bgl_dict_open("does_not_exist.lex", BGL_DICT_ON_DISK) == NULL);
    CHECK(bgl_dict_open("does_not_exist.lex", BGL_DICT_IN_MEMORY) == NULL);
}

static void test_open_txt_returns_null(void) {
    CHECK(bgl_dict_open(FIXTURE("dictionary_sample.txt"), BGL_DICT_ON_DISK) == NULL);
}

static void test_lookup(BglDictMode mode) {
    BglDictionary* dict = open_fixture_mode("dictionary_sample.txt", mode);
    CHECK(dict != NULL);
    if (!dict) {
        return;
    }

    CHECK(bgl_dict_lookup_cstr(dict, "cat", NULL) == BGL_LOOKUP_WORD); /* also the prefix of cats */
    CHECK(bgl_dict_lookup_cstr(dict, "car", NULL) == BGL_LOOKUP_WORD);
    CHECK(bgl_dict_lookup_cstr(dict, "CATS", NULL) == BGL_LOOKUP_WORD);
    CHECK(bgl_dict_lookup_cstr(dict, "dog", NULL) == BGL_LOOKUP_WORD);
    CHECK(bgl_dict_lookup_cstr(dict, "ca", NULL) == BGL_LOOKUP_PREFIX);
    CHECK(bgl_dict_lookup_cstr(dict, "d", NULL) == BGL_LOOKUP_PREFIX);
    CHECK(bgl_dict_lookup_cstr(dict, "mouse", NULL) == BGL_LOOKUP_ABSENT);
    CHECK(bgl_dict_lookup_cstr(dict, "catz", NULL) == BGL_LOOKUP_ABSENT);
    CHECK(bgl_dict_lookup_cstr(dict, "", NULL) == BGL_LOOKUP_ABSENT);
    CHECK(bgl_dict_lookup_cstr(dict, "ca t", NULL) == BGL_LOOKUP_ABSENT);
    CHECK(bgl_dict_lookup_str(dict, "CAT\0", 4, NULL) == BGL_LOOKUP_ABSENT); /* '\0' is not a letter */
    CHECK(bgl_dict_lookup_str(dict, "CATALOG", 3, NULL) == BGL_LOOKUP_WORD);

    bgl_dict_close(dict);
}

static void test_lookup_weight(BglDictMode mode) {
    BglDictionary* dict = open_fixture_mode("dictionary_sample.txt", mode);
    CHECK(dict != NULL);
    if (!dict) {
        return;
    }

    double weight = -1.0;
    CHECK(bgl_dict_lookup_cstr(dict, "cat", &weight) == BGL_LOOKUP_WORD);
    CHECK(double_eq(weight, 2.5));
    CHECK(bgl_dict_lookup_cstr(dict, "dog", &weight) == BGL_LOOKUP_WORD);
    CHECK(double_eq(weight, 4.0));
    CHECK(bgl_dict_lookup_cstr(dict, "ca", &weight) == BGL_LOOKUP_PREFIX);
    CHECK(double_eq(weight, 0.0));
    CHECK(bgl_dict_lookup_cstr(dict, "mouse", &weight) == BGL_LOOKUP_ABSENT);
    CHECK(double_eq(weight, 0.0));

    bgl_dict_close(dict);
}

static void test_empty_dictionary(BglDictMode mode) {
    FILE* file = fopen("empty_dictionary.txt", "wb");
    CHECK(file != NULL);
    if (!file) {
        return;
    }
    fclose(file);

    CHECK(bgl_dict_build("empty_dictionary.txt", "empty_dictionary.lex"));
    BglDictionary* dict = bgl_dict_open("empty_dictionary.lex", mode);
    CHECK(dict != NULL);
    if (!dict) {
        return;
    }

    CHECK(bgl_dict_lookup_cstr(dict, "a", NULL) == BGL_LOOKUP_ABSENT);
    bgl_dict_close(dict);
}

static void test_open_truncated_lex_returns_null(BglDictMode mode) {
    CHECK(bgl_dict_build(FIXTURE("dictionary_sample.txt"), "truncated_sample.lex"));

    char* data = NULL;
    size_t size = 0;
    CHECK(bgl_read_file("truncated_sample.lex", &data, &size));
    if (!data) {
        return;
    }

    // the header says more cells than the file holds
    bgl_log_pause();
    CHECK(bgl_write_file("truncated_sample.lex", data, size - 1));
    CHECK(bgl_dict_open("truncated_sample.lex", mode) == NULL);

    // not even a full header
    CHECK(bgl_write_file("truncated_sample.lex", data, 3));
    CHECK(bgl_dict_open("truncated_sample.lex", mode) == NULL);
    bgl_log_unpause();

    BGL_FREE(data);
}

static void test_corrupted_cell_found_at_lookup(BglDictMode mode, CorruptCellFn corrupt) {
    // only MIEL goes through the L cell
    CHECK(write_corrupted_fixture("dictionary_sample.txt", "corrupted_sample.lex", 'L', corrupt));

    BglDictionary* dict = bgl_dict_open("corrupted_sample.lex", mode);
    CHECK(dict != NULL);
    if (!dict) {
        return;
    }

    bgl_log_pause();
    CHECK(bgl_dict_lookup_cstr(dict, "MIEL", NULL) == BGL_LOOKUP_ERROR);
    bgl_log_unpause();

    // the rest of the dictionary still works
    CHECK(bgl_dict_lookup_cstr(dict, "CAT", NULL) == BGL_LOOKUP_WORD);
    CHECK(bgl_dict_lookup_cstr(dict, "DOG", NULL) == BGL_LOOKUP_WORD);
    CHECK(bgl_dict_lookup_cstr(dict, "MI", NULL) == BGL_LOOKUP_PREFIX);

    bgl_dict_close(dict);
}

int main(void) {
    test_load_valid_file();
    test_build_writes_lex();
    test_build_missing_txt_writes_nothing();
    test_open_missing_lex_returns_null();
    test_open_txt_returns_null();

    const BglDictMode modes[] = { BGL_DICT_ON_DISK, BGL_DICT_IN_MEMORY };
    for (size_t i = 0; i < sizeof(modes) / sizeof(modes[0]); i++) {
        test_lookup(modes[i]);
        test_lookup_weight(modes[i]);
        test_empty_dictionary(modes[i]);
        test_open_truncated_lex_returns_null(modes[i]);
        test_corrupted_cell_found_at_lookup(modes[i], corrupt_letter);
        test_corrupted_cell_found_at_lookup(modes[i], corrupt_child_out_of_range);
        test_corrupted_cell_found_at_lookup(modes[i], corrupt_sibling_loop);
    }

    if (g_failures == 0) {
        printf("all dictionary tests passed\n");
        return 0;
    }

    fprintf(stderr, "%d dictionary test(s) failed\n", g_failures);
    return 1;
}
