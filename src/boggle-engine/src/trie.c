#include "trie.h"
#include <assert.h>
#include <string.h>
#include <ctype.h>

#include <boggle/alloc.h>
#include <boggle/log.h>

static int letter_idx(char ch);

/**
 * @brief free the whole tree
 */
static void trie_free_node(BglTrieNode* root);

/**
 * @brief walk to the bottom of the tree or return NULL if word not found
 */
static const BglTrieNode* trie_walk(const BglTrieNode* root, const char* letters);

void bgl_trie_init(BglTrie* this) {
    assert(this);

    BglTrieNode* root = (BglTrieNode*)BGL_MALLOC(sizeof(BglTrieNode));
    if (!root) {
        BGL_LOG_E("failed to allocate root for trie\n");
        return;
    }

    memset(root, 0, sizeof(BglTrieNode)); // zero memory
    *this = (BglTrie){
        .root = root,
        .word_count = 0
    };

    BGL_LOG_T("initialized bgl trie\n");
}

void bgl_trie_destroy(BglTrie* this) {
    assert(this);

    if (!this ->root) {
        BGL_LOG_W("trying to destroy uninitialized trie\n");
        return;
    }

    // free whole tree
    trie_free_node(this->root);
    this->root = NULL; // null out to avoid use after free
    this->word_count = 0;

    BGL_LOG_T("destroyed bgl trie\n");
}

void bgl_trie_insert(BglTrie* this, const char* word, double weight) {
    assert(this && this->root);

    BglTrieNode* current = this->root;

    // insert word
    const size_t len = strlen(word);
    for (const char* it = word; it < word + len; it++) {
        int idx = letter_idx(*it);
        if (idx < 0) {
            BGL_LOG_E("invalid char '%c' in word \"%s\", aborting insert\n", *it, word);
            return;
        }

        // check if node already exists
        BglTrieNode** slot = &current->children[idx];
        if (!*slot) {
            BglTrieNode* node = (BglTrieNode*)BGL_MALLOC(sizeof(BglTrieNode));
            if (!node) {
                BGL_LOG_E("failed to allocate node for letter %c\n", *it);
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

bool bgl_trie_contains(const BglTrie* this, const char* word) {
    assert(this && this->root);
    const BglTrieNode* bottom = trie_walk(this->root, word);

    return bottom != NULL && bottom->is_word;
}

bool bgl_trie_has_prefix(const BglTrie* this, const char* prefix) {
    assert(this && this->root);
    const BglTrieNode* bottom = trie_walk(this->root, prefix);

    return bottom != NULL;
}

double bgl_trie_word_weight(const BglTrie* this, const char* word) {
    assert(this && this->root);
    const BglTrieNode* bottom = trie_walk(this->root, word);

    return bottom && bottom->is_word ? bottom->weight : 0.0;
}


static int letter_idx(char ch) {
    if (!(('a' <= ch && ch <= 'z') || ('A' <= ch && ch <= 'Z'))) {
        return -1;
    }
    return tolower((unsigned char)ch) - 'a';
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

static const BglTrieNode* trie_walk(const BglTrieNode* root, const char* letters) {
    const BglTrieNode* current = root;

    const size_t len = strlen(letters);
    for (const char* it = letters; it < letters + len; it++) {
        int idx = letter_idx(*it);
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
