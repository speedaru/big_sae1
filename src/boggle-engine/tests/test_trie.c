#include "../src/trie.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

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

// number of nodes in a sibling list
static size_t count_siblings(const BglTrieNode* head) {
    size_t n = 0;
    for (; head; head = head->next) {
        n++;
    }
    return n;
}

static const BglTrieNode* find_sibling(const BglTrieNode* head, char letter) {
    for (; head; head = head->next) {
        if (head->letter == letter) {
            return head;
        }
    }
    return NULL;
}

static void test_empty_trie(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    CHECK(trie.root == NULL);
    CHECK(trie.word_count == 0);
    CHECK(!bgl_trie_contains_cstr(&trie, "CAT"));
    CHECK(!bgl_trie_has_prefix_cstr(&trie, "C"));
    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "CAT"), 0.0));

    bgl_trie_destroy(&trie);
    CHECK(trie.root == NULL);
}

static void test_insert_and_contains(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "CAT", 1.0);

    CHECK(bgl_trie_contains_cstr(&trie, "CAT"));
    CHECK(!bgl_trie_contains_cstr(&trie, "CA"));   // prefix, not a word
    CHECK(!bgl_trie_contains_cstr(&trie, "CATS")); // never inserted
    CHECK(bgl_trie_has_prefix_cstr(&trie, "C"));
    CHECK(bgl_trie_has_prefix_cstr(&trie, "CA"));
    CHECK(bgl_trie_has_prefix_cstr(&trie, "CAT"));
    CHECK(!bgl_trie_has_prefix_cstr(&trie, "CATS"));
    CHECK(!bgl_trie_has_prefix_cstr(&trie, "DOG"));
    CHECK(trie.word_count == 1);

    bgl_trie_destroy(&trie);
}

static void test_node_layout(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "AB", 4.0);

    // A -> B -> '\0' (the terminator carries the weight)
    CHECK(trie.root && trie.root->letter == 'A');
    CHECK(trie.root && trie.root->next == NULL);
    const BglTrieNode* b = trie.root ? trie.root->child : NULL;
    CHECK(b && b->letter == 'B');
    const BglTrieNode* term = b ? b->child : NULL;
    CHECK(term && term->letter == '\0');
    CHECK(term && term->child == NULL && term->next == NULL);
    CHECK(term && double_eq(term->weight, 4.0));

    bgl_trie_destroy(&trie);
}

static void test_word_weight(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "CAT", 2.5);

    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "CAT"), 2.5));
    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "DOG"), 0.0)); // not present
    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "CA"), 0.0));  // prefix only

    bgl_trie_destroy(&trie);
}

static void test_word_and_its_prefix(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "CAT", 1.0);
    bgl_trie_insert_cstr(&trie, "CA", 2.0);

    CHECK(bgl_trie_contains_cstr(&trie, "CAT"));
    CHECK(bgl_trie_contains_cstr(&trie, "CA"));
    CHECK(!bgl_trie_contains_cstr(&trie, "C"));
    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "CA"), 2.0));
    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "CAT"), 1.0));
    CHECK(trie.word_count == 2);

    bgl_trie_destroy(&trie);
}

// the terminator is appended after the longer word's branch: lookups must not
// assume it is the first sibling
static void test_longer_word_inserted_first(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "CATS", 1.0);
    bgl_trie_insert_cstr(&trie, "CAT", 2.0);

    CHECK(bgl_trie_contains_cstr(&trie, "CATS"));
    CHECK(bgl_trie_contains_cstr(&trie, "CAT"));
    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "CAT"), 2.0));
    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "CATS"), 1.0));
    CHECK(trie.word_count == 2);

    bgl_trie_destroy(&trie);
}

static void test_shared_prefix_words(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "CAT", 1.0);
    bgl_trie_insert_cstr(&trie, "CAR", 2.0);
    bgl_trie_insert_cstr(&trie, "COT", 3.0);
    bgl_trie_insert_cstr(&trie, "DOG", 4.0);

    CHECK(trie.word_count == 4);
    CHECK(bgl_trie_contains_cstr(&trie, "CAT"));
    CHECK(bgl_trie_contains_cstr(&trie, "CAR"));
    CHECK(bgl_trie_contains_cstr(&trie, "COT"));
    CHECK(bgl_trie_contains_cstr(&trie, "DOG"));
    CHECK(!bgl_trie_contains_cstr(&trie, "CAB"));
    CHECK(bgl_trie_has_prefix_cstr(&trie, "CO"));
    CHECK(!bgl_trie_has_prefix_cstr(&trie, "CU"));
    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "COT"), 3.0));

    // C and D at the top level, A and O under C
    CHECK(count_siblings(trie.root) == 2);
    const BglTrieNode* c = find_sibling(trie.root, 'C');
    CHECK(c != NULL);
    CHECK(c && count_siblings(c->child) == 2);
    CHECK(c && find_sibling(c->child, 'A') != NULL);
    CHECK(c && find_sibling(c->child, 'O') != NULL);

    bgl_trie_destroy(&trie);
}

static void test_duplicate_insert(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "CAT", 1.0);
    bgl_trie_insert_cstr(&trie, "CAT", 2.0); // same word, new weight

    CHECK(trie.word_count == 1);
    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "CAT"), 2.0)); // last write wins
    CHECK(count_siblings(trie.root) == 1);

    bgl_trie_destroy(&trie);
}

static void test_word_count(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    for (char letter = 'A'; letter <= 'Z'; letter++) {
        bgl_trie_insert_str(&trie, &letter, 1, 1.0);
    }

    CHECK(trie.word_count == 26);
    CHECK(count_siblings(trie.root) == 26);
    CHECK(bgl_trie_contains_cstr(&trie, "A"));
    CHECK(bgl_trie_contains_cstr(&trie, "Z"));

    bgl_trie_destroy(&trie);
}

static void test_lowercase_is_normalized(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "cat", 1.0);

    CHECK(trie.root && trie.root->letter == 'C'); // stored uppercase
    CHECK(bgl_trie_contains_cstr(&trie, "CAT"));
    CHECK(bgl_trie_contains_cstr(&trie, "cat"));
    CHECK(bgl_trie_contains_cstr(&trie, "cAt"));
    CHECK(bgl_trie_has_prefix_cstr(&trie, "ca"));

    bgl_trie_insert_cstr(&trie, "CAT", 2.0); // same word as "cat"
    CHECK(trie.word_count == 1);

    bgl_trie_destroy(&trie);
}

static void test_insert_str_uses_length(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_str(&trie, "CATALOG", 3, 1.0); // only "CAT"

    CHECK(bgl_trie_contains_cstr(&trie, "CAT"));
    CHECK(!bgl_trie_contains_cstr(&trie, "CATALOG"));
    CHECK(!bgl_trie_has_prefix_cstr(&trie, "CATA"));
    CHECK(bgl_trie_contains_str(&trie, "CATALOG", 3));
    CHECK(bgl_trie_has_prefix_str(&trie, "CATALOG", 2));
    CHECK(double_eq(bgl_trie_word_weight_str(&trie, "CATALOG", 3), 1.0));

    bgl_trie_destroy(&trie);
}

static void test_empty_and_embedded_nul_lookups(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    CHECK(!bgl_trie_has_prefix_cstr(&trie, "")); // empty trie has no prefix at all

    bgl_trie_insert_cstr(&trie, "CAT", 1.0);

    CHECK(bgl_trie_has_prefix_cstr(&trie, "")); // empty prefix matches a non-empty trie
    CHECK(!bgl_trie_contains_cstr(&trie, ""));
    CHECK(!bgl_trie_contains_str(&trie, "CAT\0", 4)); // '\0' is not a letter
    CHECK(!bgl_trie_has_prefix_str(&trie, "CA\0", 3));

    bgl_trie_destroy(&trie);
}

static void test_empty_word_is_rejected(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "", 1.0);
    bgl_trie_insert_str(&trie, NULL, 0, 1.0);

    CHECK(trie.word_count == 0);
    CHECK(trie.root == NULL);
    CHECK(!bgl_trie_contains_cstr(&trie, ""));

    bgl_trie_destroy(&trie);
}

// a word with an invalid char must be rejected as a whole, leaving no orphan nodes
static void test_invalid_char_is_rejected(void) {
    BglTrie trie;
    bgl_trie_create(&trie);

    bgl_trie_insert_cstr(&trie, "CA T", 1.0); // space
    bgl_trie_insert_cstr(&trie, "C4T", 1.0);  // digit
    bgl_trie_insert_cstr(&trie, "CAT'", 1.0); // apostrophe

    CHECK(trie.word_count == 0);
    CHECK(trie.root == NULL);

    bgl_trie_insert_cstr(&trie, "CAT", 1.0);
    bgl_trie_insert_cstr(&trie, "CAX1", 1.0); // shares "CA" with CAT, then fails

    CHECK(trie.word_count == 1);
    CHECK(!bgl_trie_has_prefix_cstr(&trie, "CAX"));
    CHECK(!bgl_trie_contains_cstr(&trie, "CA T"));
    CHECK(!bgl_trie_has_prefix_cstr(&trie, "CA T"));
    CHECK(double_eq(bgl_trie_word_weight_cstr(&trie, "CA T"), 0.0));

    bgl_trie_destroy(&trie);
}

static void test_null_trie_insert_does_not_crash(void) {
    bgl_trie_insert_cstr(NULL, "CAT", 1.0);
}

// meaningful only when BGL_HOOK_ALLOC is defined (Debug build), otherwise 0 == 0
static void test_destroy_frees_everything(void) {
    size_t before = bgl_alloc_bytes_allocated();

    BglTrie trie;
    bgl_trie_create(&trie);
    bgl_trie_insert_cstr(&trie, "CAT", 1.0);
    bgl_trie_insert_cstr(&trie, "CAR", 1.0);
    bgl_trie_insert_cstr(&trie, "DOG", 1.0);
    bgl_trie_destroy(&trie);

    CHECK(bgl_alloc_bytes_allocated() == before);

    // destroying an empty trie is fine too
    bgl_trie_create(&trie);
    bgl_trie_destroy(&trie);
    CHECK(bgl_alloc_bytes_allocated() == before);
}

int main(void) {
    test_empty_trie();
    test_insert_and_contains();
    test_node_layout();
    test_word_weight();
    test_word_and_its_prefix();
    test_longer_word_inserted_first();
    test_shared_prefix_words();
    test_duplicate_insert();
    test_word_count();
    test_lowercase_is_normalized();
    test_insert_str_uses_length();
    test_empty_and_embedded_nul_lookups();
    test_empty_word_is_rejected();
    test_invalid_char_is_rejected();
    test_null_trie_insert_does_not_crash();
    test_destroy_frees_everything();

    if (g_failures == 0) {
        printf("all trie tests passed\n");
        return 0;
    }

    fprintf(stderr, "%d trie test(s) failed\n", g_failures);
    return 1;
}
