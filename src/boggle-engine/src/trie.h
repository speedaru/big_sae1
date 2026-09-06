#ifndef BGL_TRIE_H
#define BGL_TRIE_H

#include <stdbool.h>
#include <stddef.h>

#include "boggle/export.h"
#include "boggle/dictionary.h"

/**
 * private implementation for BglDictionary (check include/boggle/dictionary.h)
 * not part of the public api
 */

#define BGL_TRIE_ALPHABET_SIZE 26

typedef struct BglTrieNode {
    struct BglTrieNode* children[BGL_TRIE_ALPHABET_SIZE];
    bool is_word;
    double weight;
} BglTrieNode;

typedef struct {
    BglTrieNode* root;
    size_t word_count;
} BglTrie;

/**
 * @brief calculate letter index in alphabet, a -> 0 z -> 26
 */
int bgl_trie_calc_letter_idx(char letter);

BGL_API void bgl_trie_create(BglTrie* trie);
BGL_API void bgl_trie_destroy(BglTrie* trie);

BGL_API void bgl_trie_insert_str(BglTrie* trie, const char* word, size_t len, double weight);
BGL_API void bgl_trie_insert_cstr(BglTrie* trie, const char* word, double weight);

BGL_API bool bgl_trie_contains_str(const BglTrie* trie, const char* word, size_t len);
BGL_API bool bgl_trie_contains_cstr(const BglTrie* trie, const char* word);

BGL_API bool bgl_trie_has_prefix_str(const BglTrie* trie, const char* prefix, size_t len);
BGL_API bool bgl_trie_has_prefix_cstr(const BglTrie* trie, const char* prefix);

BGL_API double bgl_trie_word_weight_str(const BglTrie* trie, const char* word, size_t len);
BGL_API double bgl_trie_word_weight_cstr(const BglTrie* trie, const char* word);

/**
 * @brief internal accessor for solver.c to walk the dictionary's trie directly. not part of the public API
 */
const BglTrie* bgl_dict_get_trie(const BglDictionary* dict);

#endif /* BGL_TRIE_H */
