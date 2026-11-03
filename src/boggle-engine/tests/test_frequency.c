#include <boggle/frequency.h>
#include <boggle/alloc.h>
#include <boggle/log.h>

#include <stdio.h>
#include <string.h>

#define FIXTURE(name) BGL_TEST_FIXTURES_DIR "/" name

static int g_failures = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_failures++; \
        } \
    } while (0)

static bool parse_text(const char* text, BglVector* out) {
    return bgl_freq_parse(text, strlen(text), out);
}

static const BglLetterFreq* entry_at(const BglVector* vec, size_t idx) {
    return (const BglLetterFreq*)bgl_vec_at(vec, idx);
}

static bool is_entry(const BglLetterFreq* entry, const char* letters, int weight) {
    return strcmp(entry->letter.letters, letters) == 0 && entry->weight == weight;
}

/* the example of the subject, including the "B5" without space */
static void test_subject_example(void) {
    BglVector vec = bgl_vec_create(sizeof(BglLetterFreq), 4);

    CHECK(parse_text("A 36\nB5\nC 24\nP 15\nQU 26\nR 37\n", &vec));
    CHECK(vec.size == 6);
    CHECK(is_entry(entry_at(&vec, 0), "A", 36));
    CHECK(is_entry(entry_at(&vec, 1), "B", 5));
    CHECK(is_entry(entry_at(&vec, 2), "C", 24));
    CHECK(is_entry(entry_at(&vec, 3), "P", 15));
    CHECK(is_entry(entry_at(&vec, 4), "QU", 26));
    CHECK(is_entry(entry_at(&vec, 5), "R", 37));

    bgl_vec_destroy(&vec);
}

static void test_q_alone_and_qu_are_different_entries(void) {
    BglVector vec = bgl_vec_create(sizeof(BglLetterFreq), 4);

    CHECK(parse_text("Q 2\nQU 26\n", &vec));
    CHECK(vec.size == 2);
    CHECK(is_entry(entry_at(&vec, 0), "Q", 2));
    CHECK(is_entry(entry_at(&vec, 1), "QU", 26));

    bgl_vec_destroy(&vec);
}

static void test_whitespace_crlf_and_missing_final_newline(void) {
    BglVector vec = bgl_vec_create(sizeof(BglLetterFreq), 4);

    CHECK(parse_text("  A   36  \r\n\tB\t5\r\nC 24", &vec));
    CHECK(vec.size == 3);
    CHECK(is_entry(entry_at(&vec, 0), "A", 36));
    CHECK(is_entry(entry_at(&vec, 1), "B", 5));
    CHECK(is_entry(entry_at(&vec, 2), "C", 24));

    bgl_vec_destroy(&vec);
}

static void test_comments_and_blank_lines_are_skipped(void) {
    BglVector vec = bgl_vec_create(sizeof(BglLetterFreq), 4);

    CHECK(parse_text("# header\n\n   \n  # indented comment\nA 1\n\n", &vec));
    CHECK(vec.size == 1);
    CHECK(is_entry(entry_at(&vec, 0), "A", 1));

    bgl_vec_destroy(&vec);
}

static void test_lowercase_is_stored_uppercase(void) {
    BglVector vec = bgl_vec_create(sizeof(BglLetterFreq), 4);

    CHECK(parse_text("a 3\nqu 4\n", &vec));
    CHECK(vec.size == 2);
    CHECK(is_entry(entry_at(&vec, 0), "A", 3));
    CHECK(is_entry(entry_at(&vec, 1), "QU", 4));

    bgl_vec_destroy(&vec);
}

static void test_new_entries_are_appended(void) {
    BglVector vec = bgl_vec_create(sizeof(BglLetterFreq), 4);

    CHECK(parse_text("A 1\n", &vec));
    CHECK(parse_text("B 2\n", &vec));
    CHECK(vec.size == 2);
    CHECK(is_entry(entry_at(&vec, 0), "A", 1));
    CHECK(is_entry(entry_at(&vec, 1), "B", 2));

    bgl_vec_destroy(&vec);
}

static void check_rejected(const char* text) {
    BglVector vec = bgl_vec_create(sizeof(BglLetterFreq), 4);

    CHECK(parse_text("Z 9\n", &vec));
    CHECK(!parse_text(text, &vec));
    // a failed parse must leave what was already there untouched
    if (vec.size != 1) {
        fprintf(stderr, "FAIL: \"%s\" changed the vector\n", text);
        g_failures++;
    }

    bgl_vec_destroy(&vec);
}

static void test_invalid_lines_are_rejected(void) {
    check_rejected("A 0\n");            // weight must be positive
    check_rejected("A -5\n");           // not a letter at the start of the weight
    check_rejected("A 0.5\n");          // decimal weight
    check_rejected("A\n");              // missing weight
    check_rejected("A abc\n");          // weight is not a number
    check_rejected("A 36 B 5\n");       // text after the weight
    check_rejected("5 A\n");            // weight before the letter
    check_rejected("ABC 5\n");          // more than 2 letters
    check_rejected("A1 5\n");           // digit inside the letters
    check_rejected("A 99999999999\n");  // too large for an int
    check_rejected("A 5\nA 6\n");       // same letters twice
    check_rejected("QU 5\nqu 6\n");     // same letters twice, other case
    check_rejected("A 5\nB x\n");       // error on a later line
}

static void test_empty_input_is_rejected(void) {
    BglVector vec = bgl_vec_create(sizeof(BglLetterFreq), 4);

    CHECK(!bgl_freq_parse(NULL, 0, &vec));
    CHECK(!parse_text("", &vec));
    CHECK(!parse_text("# only a comment\n\n", &vec));
    CHECK(vec.size == 0);

    bgl_vec_destroy(&vec);
}

static void test_parse_file(void) {
    BglVector vec = bgl_freq_file_parse(FIXTURE("frequency.txt"));

    CHECK(bgl_vec_valid(&vec));
    CHECK(vec.size == 26);
    CHECK(is_entry(entry_at(&vec, 0), "A", 82));
    CHECK(is_entry(entry_at(&vec, 25), "Z", 1));

    bgl_vec_destroy(&vec);
}

static void test_parse_file_failures_give_an_invalid_vector(void) {
    BglVector missing = bgl_freq_file_parse(FIXTURE("does_not_exist.txt"));
    CHECK(!bgl_vec_valid(&missing));

    // a grid is not a valid frequency file ("ABCD" has no weight)
    BglVector wrongFormat = bgl_freq_file_parse(FIXTURE("grid_sample.txt"));
    CHECK(!bgl_vec_valid(&wrongFormat));
}

static void test_memory_leaks(size_t previousBytes) {
    CHECK(bgl_alloc_bytes_allocated() == previousBytes);
}

int main(void) {
    // the invalid inputs log an error each, keep the test output readable
    bgl_log_init(NULL, BGL_LOG_NONE);

    size_t previousBytes = bgl_alloc_bytes_allocated();

    test_subject_example();
    test_q_alone_and_qu_are_different_entries();
    test_whitespace_crlf_and_missing_final_newline();
    test_comments_and_blank_lines_are_skipped();
    test_lowercase_is_stored_uppercase();
    test_new_entries_are_appended();
    test_invalid_lines_are_rejected();
    test_empty_input_is_rejected();
    test_parse_file();
    test_parse_file_failures_give_an_invalid_vector();
    test_memory_leaks(previousBytes);

    if (g_failures == 0) {
        printf("all frequency tests passed\n");
    } else {
        fprintf(stderr, "%d frequency test(s) failed\n", g_failures);
    }

    return g_failures == 0 ? 0 : 1;
}
