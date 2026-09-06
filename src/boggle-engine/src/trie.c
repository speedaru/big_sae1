#include "trie.h"
#include <assert.h>
#include <string.h>
#include <ctype.h>

#include <boggle/alloc.h>
#include <boggle/log.h>

/**
 * @brief free the whole tree
 */
static void trie_free_node(BglTrieNode* root);

/**
 * @brief walk to the bottom of the tree or return NULL if word not found
 */
static const BglTrieNode* trie_walk(const BglTrieNode* root, const char* letters, size_t len);


int bgl_trie_calc_letter_idx(char letter) {
    if (!(('a' <= letter && letter <= 'z') || ('A' <= letter && letter <= 'Z'))) {
        return -1;
    }
    return tolower((unsigned char)letter) - 'a';
}

void bgl_trie_create(BglTrie* this) {
    assert(this);

    BglTrieNode* root = (BglTrieNode*)BGL_MALLOC(sizeof(BglTrieNode));
    if (!root) {
        BGL_LOG_E("failed to allocate root for trie");
        return;
    }

    memset(root, 0, sizeof(BglTrieNode)); // zero memory
    *this = (BglTrie){
        .root = root,
        .word_count = 0
    };

    BGL_LOG_T("initialized bgl trie");
}

void bgl_trie_destroy(BglTrie* this) {
    assert(this);

    if (!this ->root) {
        BGL_LOG_W("trying to destroy uninitialized trie");
        return;
    }

    // free whole tree
    trie_free_node(this->root);
    this->root = NULL; // null out to avoid use after free
    this->word_count = 0;

    BGL_LOG_T("destroyed bgl trie");
}

void bgl_trie_insert_str(BglTrie* this, const char* word, size_t len, double weight) {
    assert(this && this->root);

    BglTrieNode* current = this->root;

    // insert word
    for (const char* it = word; it < word + len; it++) {
        int idx = bgl_trie_calc_letter_idx(*it);
        if (idx < 0) {
            BGL_LOG_E("invalid char '%c' in word \"%.*s\", aborting insert", *it, (int)len, word);
            return;
        }

        // check if node already exists
        BglTrieNode** slot = &current->children[idx];
        if (!*slot) {
            BglTrieNode* node = (BglTrieNode*)BGL_MALLOC(sizeof(BglTrieNode));
            if (!node) {
                BGL_LOG_E("failed to allocate node for letter %c", *it);
                return;
            }

            memset(node, 0, sizeof(BglTrieNode)); // zero memory
            *slot = node;
        }

        // advance to next node
        current = *slot;
    }

    bool wordAlreadyExists = current->is_word;

    // set is_word in last letter node
    current->is_word = true;
    current->weight = weight;

    // increase word counter
    if (!wordAlreadyExists) {
        this->word_count++;
    }
}

void bgl_trie_insert_cstr(BglTrie* trie, const char* word, double weight) {
    bgl_trie_insert_str(trie, word, strlen(word), weight);
}

bool bgl_trie_contains_str(const BglTrie* this, const char* word, size_t len) {
    assert(this && this->root);
    const BglTrieNode* bottom = trie_walk(this->root, word, len);

    return bottom != NULL && bottom->is_word;
}

bool bgl_trie_contains_cstr(const BglTrie* trie, const char* word) {
    return bgl_trie_contains_str(trie, word, strlen(word));
}

bool bgl_trie_has_prefix_str(const BglTrie* this, const char* prefix, size_t len) {
    assert(this && this->root);
    const BglTrieNode* bottom = trie_walk(this->root, prefix, len);

    return bottom != NULL;
}

bool bgl_trie_has_prefix_cstr(const BglTrie* trie, const char* word) {
    return bgl_trie_has_prefix_str(trie, word, strlen(word));
}

double bgl_trie_word_weight_str(const BglTrie* this, const char* word, size_t len) {
    assert(this && this->root);
    const BglTrieNode* bottom = trie_walk(this->root, word, len);

    return bottom && bottom->is_word ? bottom->weight : 0.0;
}

double bgl_trie_word_weight_cstr(const BglTrie* trie, const char* word) {
    return bgl_trie_word_weight_str(trie, word, strlen(word));
}


static void trie_free_node(BglTrieNode* root) {
    if (!root) {
        return;
    }

    // for each letter
    for (size_t i = 0; i < BGL_TRIE_ALPHABET_SIZE; i++) {
        BglTrieNode* node = root->children[i];
        if (!node) {
            continue;
        }

        trie_free_node(node);
    }

    // free this
    BGL_FREE(root);
}

static const BglTrieNode* trie_walk(const BglTrieNode* root, const char* letters, size_t len) {
    const BglTrieNode* current = root;

    for (const char* it = letters; it < letters + len; it++) {
        int idx = bgl_trie_calc_letter_idx(*it);
        if (idx < 0) {
            return NULL;
        }

        BglTrieNode* node = current->children[idx];
        if (!node) {
            return NULL;
        }

        current = node;
    }

    return current;
}
