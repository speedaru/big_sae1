#include "../src/lex.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <boggle/dictionary.h>
#include <boggle/io.h>
#include <boggle/alloc.h>

static int g_failures = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_failures++; \
        } \
    } while (0)

#define FIXTURE(name) BGL_TEST_FIXTURES_DIR "/" name
#define TMP_LEX "test_lex_tmp.lex"

static void test_round_trip(void) {
    BglTrie src;
    bgl_trie_create(&src);
    bgl_trie_insert_cstr(&src, "CAR", 1.5);
    bgl_trie_insert_cstr(&src, "CARE", 2.5);
    bgl_trie_insert_cstr(&src, "CAT", 3.0);
    bgl_trie_insert_cstr(&src, "DOG", 4.0);
    bgl_trie_insert_cstr(&src, "A", 5.0);

    CHECK(bgl_lex_save(&src, TMP_LEX));

    BglTrie dst;
    bgl_trie_create(&dst);
    CHECK(bgl_lex_load(&dst, TMP_LEX));

    CHECK(dst.word_count == 5);
    CHECK(bgl_trie_contains_cstr(&dst, "CAR"));
    CHECK(bgl_trie_contains_cstr(&dst, "CARE"));
    CHECK(bgl_trie_contains_cstr(&dst, "CAT"));
    CHECK(bgl_trie_contains_cstr(&dst, "DOG"));
    CHECK(bgl_trie_contains_cstr(&dst, "A"));
    CHECK(!bgl_trie_contains_cstr(&dst, "CA"));
    CHECK(bgl_trie_has_prefix_cstr(&dst, "CA"));
    CHECK(!bgl_trie_contains_cstr(&dst, "DO"));
    CHECK(fabs(bgl_trie_word_weight_cstr(&dst, "CARE") - 2.5) < 1e-9);
    CHECK(fabs(bgl_trie_word_weight_cstr(&dst, "A") - 5.0) < 1e-9);

    bgl_trie_destroy(&src);
    bgl_trie_destroy(&dst);
}

static void test_layout(void) {
    BglTrie trie;
    bgl_trie_create(&trie);
    bgl_trie_insert_cstr(&trie, "AB", 1.0);
    bgl_trie_insert_cstr(&trie, "AC", 2.0);
    CHECK(bgl_lex_save(&trie, TMP_LEX));
    bgl_trie_destroy(&trie);

    char* data = NULL;
    size_t size = 0;
    CHECK(bgl_read_file(TMP_LEX, &data, &size));
    if (!data) {
        return;
    }

    BglLexHeader header;
    memcpy(&header, data, sizeof(header));
    CHECK(header.header_size == sizeof(BglLexHeader));
    CHECK(header.cell_size == sizeof(BglLexCell));
    CHECK(header.word_count == 2);
    // A, B, '\0', C, '\0'
    CHECK(header.cell_count == 5);
    CHECK(size == sizeof(BglLexHeader) + 5 * sizeof(BglLexCell));

    BglLexCell cells[5];
    memcpy(cells, data + sizeof(header), sizeof(cells));
    CHECK(cells[0].elem == 'A' && cells[0].child == 1 && cells[0].sibling == -1);
    CHECK(cells[1].elem == 'B' && cells[1].child == 2 && cells[1].sibling == 3);
    CHECK(cells[2].elem == '\0' && cells[2].child == -1 && cells[2].sibling == -1);
    CHECK(cells[3].elem == 'C' && cells[3].child == 4 && cells[3].sibling == -1);
    CHECK(cells[4].elem == '\0' && cells[4].child == -1 && cells[4].sibling == -1);
    CHECK(fabs(cells[4].weight - 2.0) < 1e-9);

    BGL_FREE(data);
}

static void test_empty_trie(void) {
    BglTrie src;
    bgl_trie_create(&src);
    CHECK(bgl_lex_save(&src, TMP_LEX));

    BglTrie dst;
    bgl_trie_create(&dst);
    CHECK(bgl_lex_load(&dst, TMP_LEX));
    CHECK(dst.root == NULL && dst.word_count == 0);

    bgl_trie_destroy(&src);
    bgl_trie_destroy(&dst);
}

static void test_dictionary_round_trip(void) {
    CHECK(bgl_dict_build(FIXTURE("dictionary_sample.txt"), TMP_LEX));

    BglDictionary* lex = bgl_dict_open(TMP_LEX, BGL_DICT_ON_DISK);
    CHECK(lex != NULL);
    if (lex) {
        double weight = 0.0;
        CHECK(bgl_dict_lookup_cstr(lex, "CAT", &weight) == BGL_LOOKUP_WORD);
        CHECK(fabs(weight - 2.5) < 1e-9);
        CHECK(bgl_dict_lookup_cstr(lex, "CATS", NULL) == BGL_LOOKUP_WORD);
        CHECK(bgl_dict_lookup_cstr(lex, "MIEL", NULL) == BGL_LOOKUP_WORD);
        CHECK(bgl_dict_lookup_cstr(lex, "CA", NULL) == BGL_LOOKUP_PREFIX);
        CHECK(bgl_dict_lookup_cstr(lex, "DOG", &weight) == BGL_LOOKUP_WORD);
        CHECK(fabs(weight - 4.0) < 1e-9);
        bgl_dict_close(lex);
    }
}

// loads data as a .lex file and returns whether the loader accepted it
static bool load_bytes(const void* data, size_t size) {
    CHECK(bgl_write_file(TMP_LEX, data, size));

    BglTrie trie;
    bgl_trie_create(&trie);
    bool ok = bgl_lex_load(&trie, TMP_LEX);
    bgl_trie_destroy(&trie);
    return ok;
}

static void test_corrupted_files(void) {
    BglTrie trie;
    bgl_trie_create(&trie);
    bgl_trie_insert_cstr(&trie, "AB", 1.0);
    CHECK(bgl_lex_save(&trie, TMP_LEX));
    bgl_trie_destroy(&trie);

    char* good = NULL;
    size_t size = 0;
    CHECK(bgl_read_file(TMP_LEX, &good, &size));
    if (!good) {
        return;
    }
    CHECK(load_bytes(good, size));

    // truncated and too small
    CHECK(!load_bytes(good, size - 1));
    CHECK(!load_bytes(good, 3));
    CHECK(!load_bytes(good, 0));

    // wrong header size
    char* bad = (char*)BGL_MALLOC(size);
    memcpy(bad, good, size);
    uint32_t wrong = 99;
    memcpy(bad, &wrong, sizeof(wrong));
    CHECK(!load_bytes(bad, size));

    // child pointing back to itself (cycle)
    memcpy(bad, good, size);
    BglLexCell cell;
    memcpy(&cell, bad + sizeof(BglLexHeader), sizeof(cell));
    cell.child = 0;
    memcpy(bad + sizeof(BglLexHeader), &cell, sizeof(cell));
    CHECK(!load_bytes(bad, size));

    // index out of range
    memcpy(bad, good, size);
    memcpy(&cell, bad + sizeof(BglLexHeader), sizeof(cell));
    cell.child = 1000;
    memcpy(bad + sizeof(BglLexHeader), &cell, sizeof(cell));
    CHECK(!load_bytes(bad, size));

    // lowercase letter
    memcpy(bad, good, size);
    memcpy(&cell, bad + sizeof(BglLexHeader), sizeof(cell));
    cell.elem = 'a';
    memcpy(bad + sizeof(BglLexHeader), &cell, sizeof(cell));
    CHECK(!load_bytes(bad, size));

    // word count lies
    memcpy(bad, good, size);
    uint32_t words = 7;
    memcpy(bad + sizeof(uint32_t), &words, sizeof(words));
    CHECK(!load_bytes(bad, size));

    BGL_FREE(bad);
    BGL_FREE(good);
}

static void test_missing_file(void) {
    BglTrie trie;
    bgl_trie_create(&trie);
    CHECK(!bgl_lex_load(&trie, "this_file_does_not_exist.lex"));
    bgl_trie_destroy(&trie);
    CHECK(bgl_dict_open("this_file_does_not_exist.lex", BGL_DICT_ON_DISK) == NULL);
}

int main(void) {
    test_round_trip();
    test_layout();
    test_empty_trie();
    test_dictionary_round_trip();
    test_corrupted_files();
    test_missing_file();

    remove(TMP_LEX);

    if (g_failures > 0) {
        fprintf(stderr, "%d lex check(s) failed\n", g_failures);
        return 1;
    }
    printf("all lex tests passed\n");
    return 0;
}
