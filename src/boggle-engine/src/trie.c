#include "trie.h"
#include <assert.h>
#include <string.h>
#include <ctype.h>

#include <boggle/alloc.h>
#include <boggle/log.h>


static BglTrieNode* trie_node_create(char letter, double weight, BglTrieNode* next, BglTrieNode* child);

// frees the whole tree
static void trie_node_free(BglTrieNode* root);

/**
 * @brief searches horizontally for the target letter in the linked list
 * @return node that contains letter, NULL if not found
 * @param outTail optional, contains last node if letter is not found
 */
static BglTrieNode* trie_node_find(BglTrieNode* root, char letter, BglTrieNode** outTail);

// walks the letters (without the terminator) and returns the node of the last letter, NULL if not found
static BglTrieNode* trie_walk(BglTrieNode* root, const char* letters, size_t len);

// returns the null terminator if node forms a word, otherwise returns NULL
static BglTrieNode* trie_node_terminator(const BglTrieNode* node) {
    return trie_node_find(node->child, '\0', NULL);
}


void bgl_trie_create(BglTrie* this) {
    assert(this);

    *this = (BglTrie){
        .root = NULL,
        .word_count = 0
    };

    BGL_LOG_T("initialized bgl trie");
}

void bgl_trie_destroy(BglTrie* this) {
    assert(this);

    // free whole tree
    trie_node_free(this->root);
    this->root = NULL; // null out to avoid use after free
    this->word_count = 0;

    BGL_LOG_T("destroyed bgl trie");
}

void bgl_trie_insert_str(BglTrie* this, const char* word, size_t len, double weight) {
    if (!this) {
        BGL_LOG_E("trie is null");
        return;
    }

    if (!word || len == 0) {
        BGL_LOG_E("can't insert an empty word");
        return;
    }

    // validate word
    for (size_t i = 0; i < len; i++) {
        char letter = (char)toupper((unsigned char)word[i]);
        if (letter < 'A' || letter > 'Z') {
            BGL_LOG_E("invalid char '%c' in word '%.*s'", word[i], (int)len, word);
            return;
        }
    }

    BglTrieNode** slot = &this->root; // slot holding the head of the current sibling list
    BglTrieNode* node = NULL;
    bool created = false;

    for (size_t i = 0; i <= len; i++) {
        char letter = i < len ? toupper((unsigned char)word[i]) : '\0';

        BglTrieNode* tail = NULL;
        node = trie_node_find(*slot, letter, &tail);
        if (!node) {
            node = trie_node_create(letter, 0.0, NULL, NULL);
            if (!node) {
                BGL_LOG_E("failed to insert letter '%c'", letter);
                return;
            }

            if (tail) {
                tail->next = node; // append to the list
            }
            else {
                *slot = node; // set first node of the linked list
            }
            created = true;
        }

        slot = &node->child;
    }

    // node is the null terminator
    node->weight = weight;
    if (created) {
        this->word_count++;
    }
}

void bgl_trie_insert_cstr(BglTrie* trie, const char* word, double weight) {
    bgl_trie_insert_str(trie, word, strlen(word), weight);
}

bool bgl_trie_contains_str(const BglTrie* this, const char* word, size_t len) {
    assert(this);
    const BglTrieNode* last = trie_walk(this->root, word, len);

    return last && trie_node_terminator(last);
}

bool bgl_trie_contains_cstr(const BglTrie* trie, const char* word) {
    return bgl_trie_contains_str(trie, word, strlen(word));
}

bool bgl_trie_has_prefix_str(const BglTrie* this, const char* prefix, size_t len) {
    assert(this);

    // empty prefix matches any non empty trie
    if (len == 0) {
        return this->root != NULL;
    }

    return trie_walk(this->root, prefix, len) != NULL;
}

bool bgl_trie_has_prefix_cstr(const BglTrie* trie, const char* word) {
    return bgl_trie_has_prefix_str(trie, word, strlen(word));
}

double bgl_trie_word_weight_str(const BglTrie* this, const char* word, size_t len) {
    assert(this);
    const BglTrieNode* last = trie_walk(this->root, word, len);
    const BglTrieNode* terminator = last ? trie_node_terminator(last) : NULL;

    return terminator ? terminator->weight : 0.0;
}

double bgl_trie_word_weight_cstr(const BglTrie* trie, const char* word) {
    return bgl_trie_word_weight_str(trie, word, strlen(word));
}


const BglTrieNode* bgl_trie_find_sibling(const BglTrieNode* head, char letter) {
    return trie_node_find((BglTrieNode*)head, letter, NULL);
}

const BglTrieNode* bgl_trie_terminator(const BglTrieNode* node) {
    return node ? trie_node_terminator(node) : NULL;
}

static BglTrieNode* trie_node_create(char letter, double weight, BglTrieNode* next, BglTrieNode* child) {
    BglTrieNode* node = (BglTrieNode*)BGL_MALLOC(sizeof(BglTrieNode));
    if (!node) {
        BGL_LOG_E("failed to allocate memory for trie node");
        return NULL;
    }

    *node = (BglTrieNode){
        .next = next,
        .child = child,
        .letter = letter,
        .weight = weight
    };

    return node;
}

static void trie_node_free(BglTrieNode* root) {
    if (!root) {
        return;
    }

    // free linked list
    for (BglTrieNode* current = root; current != NULL;) {
        BglTrieNode* next = current->next;
        
        // free child nodes
        trie_node_free(current->child);

        // free current node
        BGL_FREE(current);

        current = next;
    }
}

static BglTrieNode* trie_node_find(BglTrieNode* root, char letter, BglTrieNode** outTail) {
    BglTrieNode* curr = root;
    BglTrieNode* prev = NULL;
    while (curr) {
        if (curr->letter == letter) {
            return curr;
        }

        prev = curr;
        curr = curr->next;
    }

    if (outTail) {
        *outTail = prev;
    }

    return NULL;
}

static BglTrieNode* trie_walk(BglTrieNode* root, const char* letters, size_t len) {
    BglTrieNode* list = root;
    BglTrieNode* node = NULL;

    for (size_t i = 0; i < len; i++) {
        char letter = toupper((unsigned char)letters[i]);

        node = trie_node_find(list, letter, NULL);
        if (!node) {
            return NULL;
        }

        list = node->child;
    }

    return node;
}

