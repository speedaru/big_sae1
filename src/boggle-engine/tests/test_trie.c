#include "../src/trie.h"

#include <math.h>
#include <stdio.h>

#include <boggle/alloc.h>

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

static void test_init_is_empty(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    CHECK(trie.root != NULL);
    CHECK(trie.word_count == 0);
    CHECK(!bgl_trie_contains_cstr(&trie, "cat"));
    CHECK(!bgl_trie_has_prefix_cstr(&trie, "c"));

    bgl_trie_destroy(&trie);
}

static void test_insert_and_contains(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "cat", 1.0);

    CHECK(bgl_trie_contains_cstr(&trie, "cat"));
    CHECK(!bgl_trie_contains_cstr(&trie, "ca"));   /* prefix, not a full word */
    CHECK(!bgl_trie_contains_cstr(&trie, "cats")); /* never inserted */
    CHECK(bgl_trie_has_prefix_cstr(&trie, "c"));
    CHECK(bgl_trie_has_prefix_cstr(&trie, "ca"));
    CHECK(bgl_trie_has_prefix_cstr(&trie, "cat"));
    CHECK(!bgl_trie_has_prefix_cstr(&trie, "dog"));

    bgl_trie_destroy(&trie);
}

static void test_word_weight(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "cat", 2.5);

    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "cat"), 2.5));
    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "dog"), 0.0)); /* not present */

    bgl_trie_destroy(&trie);
}

/* Words sharing a common prefix must all remain reachable -- this is the
 * whole point of a trie, and the case most likely to expose a broken
 * insert (e.g. one that overwrites an existing child node instead of
 * reusing it). */
static void test_shared_prefix_words(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "cat", 1.0);
    bgl_trie_insert_cstr(&trie, "car", 2.0);
    bgl_trie_insert_cstr(&trie, "cats", 3.0);

    CHECK(bgl_trie_contains_cstr(&trie, "cat"));
    CHECK(bgl_trie_contains_cstr(&trie, "car"));
    CHECK(bgl_trie_contains_cstr(&trie, "cats"));
    CHECK(!bgl_trie_contains_cstr(&trie, "ca"));
    CHECK(trie.word_count == 3);

    bgl_trie_destroy(&trie);
}

static void test_word_count(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "a", 1.0);
    bgl_trie_insert_cstr(&trie, "b", 1.0);
    bgl_trie_insert_cstr(&trie, "c", 1.0);

    CHECK(trie.word_count == 3);

    bgl_trie_destroy(&trie);
}

static void test_duplicate_insert_does_not_inflate_count(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "cat", 1.0);
    bgl_trie_insert_cstr(&trie, "cat", 2.0); /* same word again, different weight */

    CHECK(trie.word_count == 1);
    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "cat"), 2.0)); /* last write wins */

    bgl_trie_destroy(&trie);
}

/* A word containing a non-letter character (space, digit, apostrophe...)
 * can never have been inserted, so lookups on it must fail cleanly
 * instead of indexing children[] out of bounds. */
static void test_invalid_char_is_rejected(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "ca t", 1.0); /* invalid: contains a space */

    CHECK(trie.word_count == 0); /* insert must have aborted, not partially applied */
    CHECK(!bgl_trie_contains_cstr(&trie, "ca t"));
    CHECK(!bgl_trie_has_prefix_cstr(&trie, "ca t"));
    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "ca t"), 0.0));

    bgl_trie_destroy(&trie);
}

/* Only meaningful in a Debug build, where the `boggle` target defines
 * BGL_HOOK_ALLOC so BGL_MALLOC/BGL_FREE inside trie2.c route through the
 * tracked allocator. In Release this trivially passes (0 == 0). */
static void test_destroy_frees_everything(void) {
    size_t before = bgl_alloc_bytes_allocated();

    BglTrie trie;
    bgl_trie_create(&trie);
    bgl_trie_insert_cstr(&trie, "cat", 1.0);
    bgl_trie_insert_cstr(&trie, "car", 1.0);
    bgl_trie_destroy(&trie);

    size_t after = bgl_alloc_bytes_allocated();
    CHECK(after == before);
}

int main(void) {
    test_init_is_empty();
    test_insert_and_contains();
    test_word_weight();
    test_shared_prefix_words();
    test_word_count();
    test_duplicate_insert_does_not_inflate_count();
    test_invalid_char_is_rejected();
    test_destroy_frees_everything();

    if (g_failures == 0) {
        printf("all trie tests passed\n");
        return 0;
    }

    fprintf(stderr, "%d trie test(s) failed\n", g_failures);
    return 1;
}
