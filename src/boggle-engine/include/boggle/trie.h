#ifndef BOGGLE_TRIE_H
#define BOGGLE_TRIE_H

#include <stdbool.h>
#include <stddef.h>

/* Private implementation detail backing BoggleDictionary (see
 * include/boggle/dictionary.h). Not part of the public API: do not
 * include this header outside of src/. */

#define BOGGLE_TRIE_ALPHABET_SIZE 26

typedef struct BoggleTrieNode {
    struct BoggleTrieNode *children[BOGGLE_TRIE_ALPHABET_SIZE];
    bool is_word;
    double weight;
} BoggleTrieNode;

typedef struct {
    BoggleTrieNode *root;
    size_t word_count;
} BoggleTrie;

void boggle_trie_init(BoggleTrie *trie);
void boggle_trie_insert(BoggleTrie *trie, const char *word, double weight);
bool boggle_trie_contains(const BoggleTrie *trie, const char *word);
bool boggle_trie_has_prefix(const BoggleTrie *trie, const char *prefix);
double boggle_trie_word_weight(const BoggleTrie *trie, const char *word);
void boggle_trie_destroy(BoggleTrie *trie);

#endif /* BOGGLE_TRIE_H */
