#include "../src/lex.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <boggle/dictionary.h>
#include <boggle/io.h>
#include <boggle/alloc.h>
#include <boggle/log.h>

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
    bgl_trie_destroy(&src);

    BglDictionary* dict = bgl_dict_open(TMP_LEX, BGL_DICT_ON_DISK);
    CHECK(dict != NULL);
    if (!dict) {
        return;
    }

    double weight = 0.0;
    CHECK(bgl_dict_lookup_cstr(dict, "CAR", NULL) == BGL_LOOKUP_WORD);
    CHECK(bgl_dict_lookup_cstr(dict, "CARE", &weight) == BGL_LOOKUP_WORD);
    CHECK(fabs(weight - 2.5) < 1e-9);
    CHECK(bgl_dict_lookup_cstr(dict, "CAT", NULL) == BGL_LOOKUP_WORD);
    CHECK(bgl_dict_lookup_cstr(dict, "DOG", NULL) == BGL_LOOKUP_WORD);
    CHECK(bgl_dict_lookup_cstr(dict, "A", &weight) == BGL_LOOKUP_WORD);
    CHECK(fabs(weight - 5.0) < 1e-9);
    CHECK(bgl_dict_lookup_cstr(dict, "CA", NULL) == BGL_LOOKUP_PREFIX);
    CHECK(bgl_dict_lookup_cstr(dict, "DO", NULL) == BGL_LOOKUP_PREFIX);
    CHECK(bgl_dict_lookup_cstr(dict, "B", NULL) == BGL_LOOKUP_ABSENT);

    bgl_dict_close(dict);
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
    bgl_trie_destroy(&src);

    BglDictionary* dict = bgl_dict_open(TMP_LEX, BGL_DICT_ON_DISK);
    CHECK(dict != NULL);
    if (!dict) {
        return;
    }

    CHECK(bgl_dict_lookup_cstr(dict, "A", NULL) == BGL_LOOKUP_ABSENT);
    bgl_dict_close(dict);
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

// writes data as a .lex file and returns whether bgl_dict_open accepts its header
static bool open_bytes(const void* data, size_t size) {
    CHECK(bgl_write_file(TMP_LEX, data, size));

    BglDictionary* dict = bgl_dict_open(TMP_LEX, BGL_DICT_ON_DISK);
    if (!dict) {
        return false;
    }

    bgl_dict_close(dict);
    return true;
}

// writes data as a .lex file and looks up word in it
static BglLookup lookup_in_bytes(const void* data, size_t size, const char* word) {
    CHECK(bgl_write_file(TMP_LEX, data, size));

    BglDictionary* dict = bgl_dict_open(TMP_LEX, BGL_DICT_ON_DISK);
    CHECK(dict != NULL);
    if (!dict) {
        return BGL_LOOKUP_ERROR;
    }

    const BglLookup found = bgl_dict_lookup_cstr(dict, word, NULL);
    bgl_dict_close(dict);
    return found;
}

// writes the good file with its first cell replaced by cell, then looks up AB
static BglLookup lookup_with_first_cell(const char* good, size_t size, char* bad, const BglLexCell* cell) {
    memcpy(bad, good, size);
    memcpy(bad + sizeof(BglLexHeader), cell, sizeof(*cell));
    return lookup_in_bytes(bad, size, "AB");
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
    CHECK(open_bytes(good, size));
    CHECK(lookup_in_bytes(good, size, "AB") == BGL_LOOKUP_WORD);

    bgl_log_pause();

    // the header is checked when opening: truncated and too small
    CHECK(!open_bytes(good, size - 1));
    CHECK(!open_bytes(good, 3));
    CHECK(!open_bytes(good, 0));

    // wrong header size
    char* bad = (char*)BGL_MALLOC(size);
    memcpy(bad, good, size);
    const uint32_t wrong = 99;
    memcpy(bad, &wrong, sizeof(wrong));
    CHECK(!open_bytes(bad, size));

    // the cells are checked when they're read
    BglLexCell first;
    memcpy(&first, good + sizeof(BglLexHeader), sizeof(first));

    // child pointing back to itself (cycle)
    BglLexCell cell = first;
    cell.child = 0;
    CHECK(lookup_with_first_cell(good, size, bad, &cell) == BGL_LOOKUP_ERROR);

    // index out of range
    cell = first;
    cell.child = 1000;
    CHECK(lookup_with_first_cell(good, size, bad, &cell) == BGL_LOOKUP_ERROR);

    // lowercase letter
    cell = first;
    cell.elem = 'a';
    CHECK(lookup_with_first_cell(good, size, bad, &cell) == BGL_LOOKUP_ERROR);

    bgl_log_unpause();

    BGL_FREE(bad);
    BGL_FREE(good);
}

static void test_missing_file(void) {
    bgl_log_pause();
    CHECK(bgl_dict_open("this_file_does_not_exist.lex", BGL_DICT_ON_DISK) == NULL);
    bgl_log_unpause();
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
