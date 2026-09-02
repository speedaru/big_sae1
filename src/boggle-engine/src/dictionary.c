#include <boggle/dictionary.h>
#include <assert.h>
#include <memory.h>

#include <boggle/alloc.h>
#include <boggle/log.h>
#include <boggle/io.h>
#include "trie.h"
#include <boggle/tokenizer.h>

typedef struct BglDictionary {
    BglTrie trie;
    const char* path;
} BglDictionary;

static double bgl_strtof(const char* start, const char* end);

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

    // read file
    char* data;
    size_t size;
    if (!bgl_read_file(path, &data, &size)) {
        BGL_LOG_E("failed to read file %s", path);
        bgl_dict_destroy(dic);
        return NULL;
    }

    // parse
    // split on '\n' regardless of platform: the file's line endings depend
    // on how it was authored/checked out, not on the OS we're compiling for
    BglTokenizer* fileTokenizer = bgl_tokenizer_create(data, size, "\n");
    BglTokenizer* lineTokenizer = bgl_tokenizer_create(NULL, 0, " ");
    BglToken line, word, weight;

    // iterate over lines
    while (bgl_tokenizer_next(fileTokenizer, &line)) {
        assert(line.end >= line.start);
        size_t lineLen = line.end - line.start;

        // trim trailing \r left over from CRLF line endings
        if (lineLen > 0 && line.start[lineLen - 1] == '\r') {
            lineLen--;
        }

        // skip empty lines and lines starting with #
        if (lineLen == 0 || line.start[0] == '#') {
            continue;
        }

        bgl_tokenizer_swap(lineTokenizer, line.start, lineLen);
        if (bgl_tokenizer_next(lineTokenizer, &word) && bgl_tokenizer_next(lineTokenizer, &weight)) {
            // successfuly got word and double
            double fweight = bgl_strtof(weight.start, weight.end);

            // insert word into trie
            assert(word.end >= word.start);
            bgl_trie_insert_str(&dic->trie, word.start, word.end - word.start, fweight);
            // BGL_LOG_D("word: %.*s, weight %.*s", word.end - word.start, word.start, weight.end - weight.start, weight.start);
        }
    }

    // destroy tokenizers
    bgl_tokenizer_destroy(fileTokenizer);
    bgl_tokenizer_destroy(lineTokenizer);

    // free file data
    BGL_FREE(data);

    BGL_LOG_T("initialized and loaded bgl dictionary");
    return dic;
}

void bgl_dict_destroy(BglDictionary* this) {
    assert(this);
    bgl_trie_destroy(&this->trie);
    BGL_FREE(this);

    BGL_LOG_T("destroyed bgl dictionary");
}

bool bgl_dict_contains(const BglDictionary* this, const char* word) {
    assert(this);
    return bgl_trie_contains_cstr(&this->trie, word);
}

bool bgl_dict_has_prefix(const BglDictionary* this, const char* prefix) {
    assert(this);
    return bgl_trie_has_prefix_cstr(&this->trie, prefix);
}

double bgl_dict_word_weight(const BglDictionary* this, const char* word) {
    assert(this);
    return bgl_trie_word_weight_cstr(&this->trie, word);
}


static double bgl_strtof(const char* start, const char* end) {
    assert(end >= start);

    char buff[16];
    size_t len = (size_t)(end - start);
    assert(sizeof(buff) > len);

    memcpy_s(buff, sizeof(buff), start, len);
    buff[len] = '\0';

    return strtof(buff, NULL);
}
