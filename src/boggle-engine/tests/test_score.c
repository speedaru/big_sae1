#include <boggle/score.h>
#include <boggle/vector.h>
#include <boggle/alloc.h>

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

/* Builds a BglFoundWord with a given path length (what score_compute_*
 * actually reads) and dictionary weight. The word text and path positions
 * themselves don't matter to the scorer, so they're left zeroed. */
static BglFoundWord make_found_word(size_t pathLength, double weight) {
    BglFoundWord found;
    memset(&found, 0, sizeof(found));
    found.path.length = pathLength;
    found.weight = weight;
    return found;
}

/* --- bgl_score_policy_standard(kind) ------------------------------------ */

static void test_policy_kind_standard_matches_requested_kind(void) {
    const BglScorePolicy* policy = bgl_score_policy(BGL_SCORE_STANDARD);
    CHECK(policy != NULL);
    CHECK(policy->kind == BGL_SCORE_STANDARD);
}

static void test_policy_kind_weighted_matches_requested_kind(void) {
    const BglScorePolicy* policy = bgl_score_policy(BGL_SCORE_WEIGHTED);
    CHECK(policy != NULL);
    CHECK(policy->kind == BGL_SCORE_WEIGHTED);
}

/* --- BGL_SCORE_STANDARD: points scale with word length ------------------
 * Table (src/score.c): len 3..8+ -> 1, 1, 2, 3, 5, 11. Below 3 -> 0. */

static void test_standard_score_below_min_length_is_zero(void) {
    const BglScorePolicy* policy = bgl_score_policy(BGL_SCORE_STANDARD);

    BglFoundWord len0 = make_found_word(0, 1.0);
    BglFoundWord len2 = make_found_word(2, 1.0);

    CHECK(bgl_score_word(policy, &len0) == 0);
    CHECK(bgl_score_word(policy, &len2) == 0);
}

static void test_standard_score_follows_length_table(void) {
    const BglScorePolicy* policy = bgl_score_policy(BGL_SCORE_STANDARD);

    const int expected[] = { 1, 1, 2, 3, 5 }; /* lengths 3, 4, 5, 6, 7 */
    for (size_t len = 3; len <= 7; len++) {
        BglFoundWord word = make_found_word(len, 1.0);
        CHECK(bgl_score_word(policy, &word) == expected[len - 3]);
    }
}

/* BGL_PATH_MAX_LENGTH caps a path at 8, which lands exactly on the table's
 * last entry (11) -- so this also covers the clamp for anything longer. */
static void test_standard_score_clamps_at_max_table_entry(void) {
    const BglScorePolicy* policy = bgl_score_policy(BGL_SCORE_STANDARD);

    BglFoundWord word = make_found_word(8, 1.0);
    CHECK(bgl_score_word(policy, &word) == 11);
}

/* --- BGL_SCORE_WEIGHTED: standard score scaled by dictionary weight ----- */

static void test_weighted_score_scales_standard_score_by_weight(void) {
    const BglScorePolicy* policy = bgl_score_policy(BGL_SCORE_WEIGHTED);

    /* length 5 -> standard score 2, so weighted should be 2 * weight. */
    BglFoundWord word = make_found_word(5, 3.0);
    CHECK(bgl_score_word(policy, &word) == 6);
}

static void test_weighted_score_below_min_length_is_zero_regardless_of_weight(void) {
    const BglScorePolicy* policy = bgl_score_policy(BGL_SCORE_WEIGHTED);

    BglFoundWord word = make_found_word(2, 100.0);
    CHECK(bgl_score_word(policy, &word) == 0);
}

/* --- bgl_score_words ------------------------------------------------------ */

static void test_score_words_sums_every_word(void) {
    const BglScorePolicy* policy = bgl_score_policy(BGL_SCORE_STANDARD);

    BglVector words = bgl_vec_create(sizeof(BglFoundWord), 4);
    CHECK(bgl_vec_valid(&words));

    BglFoundWord a = make_found_word(3, 1.0); /* 1 */
    BglFoundWord b = make_found_word(6, 1.0); /* 3 */
    BglFoundWord c = make_found_word(8, 1.0); /* 11 */
    bgl_vec_push_back(&words, &a);
    bgl_vec_push_back(&words, &b);
    bgl_vec_push_back(&words, &c);

    CHECK(bgl_score_words(policy, &words) == 1 + 3 + 11);

    bgl_vec_destroy(&words);
}

static void test_score_words_empty_list_is_zero(void) {
    const BglScorePolicy* policy = bgl_score_policy(BGL_SCORE_STANDARD);

    BglVector words = bgl_vec_create(sizeof(BglFoundWord), 4);
    CHECK(bgl_vec_valid(&words));

    CHECK(bgl_score_words(policy, &words) == 0);

    bgl_vec_destroy(&words);
}

/* --- bgl_score_cstr / bgl_score_cstrs: plain strings, standard policy ----- */

static void test_score_cstr_follows_length_table(void) {
    CHECK(bgl_score_cstr("") == 0);
    CHECK(bgl_score_cstr("AB") == 0);
    CHECK(bgl_score_cstr("OUI") == 1);
    CHECK(bgl_score_cstr("VIRE") == 1);
    CHECK(bgl_score_cstr("VIRES") == 2);
    CHECK(bgl_score_cstr("VIRERA") == 3);
    CHECK(bgl_score_cstr("VIRERAI") == 5);
    CHECK(bgl_score_cstr("VIRERAIS") == 11);
}

static void test_score_cstr_clamps_longer_words_at_max_table_entry(void) {
    CHECK(bgl_score_cstr("ABCDEFGHIJKLMNOP") == 11);
}

static void test_score_cstr_null_is_zero(void) {
    CHECK(bgl_score_cstr(NULL) == 0);
}

/* the subject's example: score OUI VIE -> 2 */
static void test_score_cstrs_matches_subject_example(void) {
    const char* words[] = { "OUI", "VIE" };
    CHECK(bgl_score_cstrs(words, 2) == 2);
}

static void test_score_cstrs_sums_every_word(void) {
    const char* words[] = { "OUI", "VIRERA", "VIRERAIS" };
    CHECK(bgl_score_cstrs(words, 3) == 1 + 3 + 11);
}

static void test_score_cstrs_empty_or_null_list_is_zero(void) {
    const char* words[] = { "OUI" };
    CHECK(bgl_score_cstrs(words, 0) == 0);
    CHECK(bgl_score_cstrs(NULL, 3) == 0);
}

static void test_memory_leaks(size_t previousBytes) {
    CHECK(bgl_alloc_bytes_allocated() == previousBytes);
}

int main(void) {
    size_t previousBytes = bgl_alloc_bytes_allocated();

    test_policy_kind_standard_matches_requested_kind();
    test_policy_kind_weighted_matches_requested_kind();
    test_standard_score_below_min_length_is_zero();
    test_standard_score_follows_length_table();
    test_standard_score_clamps_at_max_table_entry();
    test_weighted_score_scales_standard_score_by_weight();
    test_weighted_score_below_min_length_is_zero_regardless_of_weight();
    test_score_words_sums_every_word();
    test_score_words_empty_list_is_zero();
    test_score_cstr_follows_length_table();
    test_score_cstr_clamps_longer_words_at_max_table_entry();
    test_score_cstr_null_is_zero();
    test_score_cstrs_matches_subject_example();
    test_score_cstrs_sums_every_word();
    test_score_cstrs_empty_or_null_list_is_zero();
    test_memory_leaks(previousBytes);

    if (g_failures == 0) {
        printf("all score tests passed\n");
    } else {
        fprintf(stderr, "%d score test(s) failed\n", g_failures);
    }

    return g_failures == 0 ? 0 : 1;
}
