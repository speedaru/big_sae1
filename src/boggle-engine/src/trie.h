#ifndef BGL_TRIE_H
#define BGL_TRIE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <boggle/export.h>
#include <boggle/dictionary.h>

// in memory trie
typedef struct BglTrieNode {
    struct BglTrieNode* next;
    struct BglTrieNode* child;
    double weight;
    char letter; // uppercase
} BglTrieNode;

typedef struct {
    BglTrieNode* root;
    size_t word_count;
} BglTrie;

// on disk static trie
typedef struct {
    uint32_t header_size;
    uint32_t word_count;
    uint32_t cell_count;
    uint32_t cell_size;
} BglLexHeader;

typedef struct {
    int32_t child;
    int32_t sibling;
    double weight;
    char elem;
} BglLexCell;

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

// internal helpers for solver.c, not part of the public API
const BglTrieNode* bgl_trie_find_sibling(const BglTrieNode* head, char letter);
const BglTrieNode* bgl_trie_terminator(const BglTrieNode* node);

/**
 * @brief internal accessor for solver.c to walk the dictionary's trie directly. not part of the public API
 */
const BglTrie* bgl_dict_get_trie(const BglDictionary* dict);

#endif /* BGL_TRIE_H */
