#ifndef BGL_DICTIONARY_H
#define BGL_DICTIONARY_H

#include <stddef.h>
#include <stdbool.h>

#include <boggle/export.h>

// opaque handle
typedef struct BglDictionary BglDictionary;

/**
 * @brief loads a raw .txt dictionary, or a binary one if path ends with ".lex"
 * path can't be hanging
 */
BGL_API BglDictionary* bgl_dict_load(const char* path);

/**
 * @brief writes the dictionary as a binary .lex file
 * @return true on success
 */
BGL_API bool bgl_dict_save(const BglDictionary* this, const char* path);

BGL_API void bgl_dict_destroy(BglDictionary* this);

BGL_API bool bgl_dict_contains_cstr(const BglDictionary* this, const char* word);
BGL_API bool bgl_dict_contains_str(const BglDictionary* this, const char* word, size_t len);

BGL_API bool bgl_dict_has_prefix_cstr(const BglDictionary* this, const char* prefix);
BGL_API bool bgl_dict_has_prefix_str(const BglDictionary* this, const char* prefix, size_t len);

BGL_API double bgl_dict_word_weight_cstr(const BglDictionary* this, const char* word);
BGL_API double bgl_dict_word_weight_str(const BglDictionary* this, const char* word, size_t len);

#endif /* BGL_DICTIONARY_H */
