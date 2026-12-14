#include <boggle/dictionary.h>
#include <assert.h>

#include <boggle/alloc.h>
#include <boggle/log.h>
#include <string.h>
#include "trie.h"
#include "lex.h"
#include <boggle/file_parser.h>

typedef struct BglDictionary {
    BglTrie trie;
    const char* path;
} BglDictionary;

static void on_word_parsed(const char* token, size_t tokenLen, double weight, void* userData);

static void on_word_parsed_into_trie(const char* token, size_t tokenLen, double weight, void* userData);

static bool path_is_lex(const char* path) {
    size_t len = strlen(path);
    const size_t ext_len = 4; // .lex
    
    if (len < ext_len) {
        return false;
    }
    
    return !strcmp(path + len - ext_len, ".lex");
}

BglDictionary* bgl_dict_load(const char* path) {
    BglDictionary* dic = (BglDictionary*)BGL_MALLOC(sizeof(BglDictionary));
    if (!dic) {
        BGL_LOG_E("failed to allocate bgl dictionary");
        return NULL;
    }

    // create new dictionary instance
    *dic = (BglDictionary){
        .path = path
    };
    bgl_trie_create(&dic->trie);

    bool loaded;
    if (path_is_lex(path)) {
        loaded = bgl_lex_load(&dic->trie, path);
    }
    else {
        loaded = bgl_file_parser_parse_file(path, on_word_parsed, dic);
    }

    if (!loaded) {
        bgl_dict_destroy(dic);
        return NULL;
    }

    BGL_LOG_T("initialized and loaded bgl dictionary");
    return dic;
}

bool bgl_dict_save(const BglDictionary* this, const char* path) {
    assert(this);
    return bgl_lex_save(&this->trie, path);
}

bool bgl_dict_build(const char* txtPath, const char* lexPath) {
    if (!txtPath || !lexPath) {
        BGL_LOG_E("txt and lex paths can't be NULL");
        return false;
    }

    BglTrie trie;
    bgl_trie_create(&trie);

    bool ok = bgl_file_parser_parse_file(txtPath, on_word_parsed_into_trie, &trie);
    if (!ok) {
        goto cleanup;
    }

    ok = bgl_lex_save(&trie, lexPath);

cleanup:
    bgl_trie_destroy(&trie);
    return ok;
}

void bgl_dict_destroy(BglDictionary* this) {
    assert(this);
    bgl_trie_destroy(&this->trie);
    BGL_FREE(this);

    BGL_LOG_T("destroyed bgl dictionary");
}

bool bgl_dict_contains_cstr(const BglDictionary* this, const char* word) {
    assert(this);
    return bgl_trie_contains_cstr(&this->trie, word);
}

bool bgl_dict_contains_str(const BglDictionary* this, const char* word, size_t len) {
    assert(this);
    return bgl_trie_contains_str(&this->trie, word, len);
}

bool bgl_dict_has_prefix_cstr(const BglDictionary* this, const char* prefix) {
    assert(this);
    return bgl_trie_has_prefix_cstr(&this->trie, prefix);
}

bool bgl_dict_has_prefix_str(const BglDictionary* this, const char* prefix, size_t len) {
    assert(this);
    return bgl_trie_has_prefix_str(&this->trie, prefix, len);
}

double bgl_dict_word_weight_cstr(const BglDictionary* this, const char* word) {
    assert(this);
    return bgl_trie_word_weight_cstr(&this->trie, word);
}

double bgl_dict_word_weight_str(const BglDictionary* this, const char* word, size_t len) {
    assert(this);
    return bgl_trie_word_weight_str(&this->trie, word, len);
}

const BglTrie* bgl_dict_get_trie(const BglDictionary* this) {
    return &this->trie;
}

static void on_word_parsed(const char* token, size_t tokenLen, double weight, void* userData) {
    BglDictionary* dic = (BglDictionary*)userData;
    bgl_trie_insert_str(&dic->trie, token, tokenLen, weight);
}

static void on_word_parsed_into_trie(const char* token, size_t tokenLen, double weight, void* userData) {
    BglTrie* trie = (BglTrie*)userData;
    bgl_trie_insert_str(trie, token, tokenLen, weight);
}

