#include <boggle/dictionary.h>
#include <assert.h>

#include "trie.h"

typedef struct BglDictionary {
    BglTrie trie;
} BglDictionary;

static BglDictionary dictionary_create(BglTrie trie);

BglDictionary* bgl_dictionary_load(const char* path) {

}

void bgl_dictionary_destroy(BglDictionary* this) {
    assert(this);
    bgl_trie_destroy(&this->trie);
}

bool bgl_dictionary_contains(const BglDictionary* this, const char* word) {
    assert(this);
    return bgl_trie_contains(&this->trie, word);
}

bool bgl_dictionary_has_prefix(const BglDictionary* this, const char* prefix) {
    assert(this);
    return bgl_trie_prefix(&this->trie, word);
}

double bgl_dictionary_word_weight(const BglDictionary* this, const char* word) {

}


static BglDictionary dictionary_create(BglTrie trie) {
    return (BglDictionary){
        .trie = trie
    };
}
