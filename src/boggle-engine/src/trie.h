#ifndef BGL_TRIE_H
#define BGL_TRIE_H

#include <stdbool.h>
#include <stddef.h>

#include "boggle/export.h"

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

BGL_API void bgl_trie_init(BglTrie* trie);
BGL_API void bgl_trie_destroy(BglTrie* trie);
BGL_API void bgl_trie_insert(BglTrie* trie, const char* word, double weight);
BGL_API bool bgl_trie_contains(const BglTrie* trie, const char* word);
BGL_API bool bgl_trie_has_prefix(const BglTrie* trie, const char* prefix);
BGL_API double bgl_trie_word_weight(const BglTrie* trie, const char* word);

#endif /* BGL_TRIE_H */
