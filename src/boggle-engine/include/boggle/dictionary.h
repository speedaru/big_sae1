#ifndef BGL_DICTIONARY_H
#define BGL_DICTIONARY_H

#include <stdbool.h>

#include <boggle/export.h>

// opaque handle
typedef struct BglDictionary BglDictionary;

BGL_API BglDictionary* bgl_dictionary_load(const char* path);
BGL_API void bgl_dictionary_destroy(BglDictionary* this);
BGL_API bool bgl_dictionary_contains(const BglDictionary* this, const char* word);
BGL_API bool bgl_dictionary_has_prefix(const BglDictionary* this, const char* prefix);
BGL_API double bgl_dictionary_word_weight(const BglDictionary* this, const char* word);

#endif /* BGL_DICTIONARY_H */
