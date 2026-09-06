#ifndef BGL_DICTIONARY_H
#define BGL_DICTIONARY_H

#include <stdbool.h>

#include <boggle/export.h>

// opaque handle
typedef struct BglDictionary BglDictionary;

/**
 * @brief path can't be hanging
 */
BGL_API BglDictionary* bgl_dict_load(const char* path);

BGL_API void bgl_dict_destroy(BglDictionary* this);

BGL_API bool bgl_dict_contains(const BglDictionary* this, const char* word);

BGL_API bool bgl_dict_has_prefix(const BglDictionary* this, const char* prefix);

BGL_API double bgl_dict_word_weight(const BglDictionary* this, const char* word);

#endif /* BGL_DICTIONARY_H */
