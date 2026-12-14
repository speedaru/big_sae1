#ifndef BGL_DICTIONARY_H
#define BGL_DICTIONARY_H

#include <stddef.h>
#include <stdbool.h>

#include <boggle/export.h>

// opaque handle
typedef struct BglDictionary BglDictionary;

// loads a .txt or .lex dictionary
BGL_API BglDictionary* bgl_dict_load(const char* path);

// writes the dictionary as a .lex file
BGL_API bool bgl_dict_save(const BglDictionary* this, const char* path);

// reads a .txt dictionary and writes it as a .lex file
BGL_API bool bgl_dict_build(const char* txtPath, const char* lexPath);

BGL_API void bgl_dict_destroy(BglDictionary* this);

BGL_API bool bgl_dict_contains_cstr(const BglDictionary* this, const char* word);
BGL_API bool bgl_dict_contains_str(const BglDictionary* this, const char* word, size_t len);

BGL_API bool bgl_dict_has_prefix_cstr(const BglDictionary* this, const char* prefix);
BGL_API bool bgl_dict_has_prefix_str(const BglDictionary* this, const char* prefix, size_t len);

BGL_API double bgl_dict_word_weight_cstr(const BglDictionary* this, const char* word);
BGL_API double bgl_dict_word_weight_str(const BglDictionary* this, const char* word, size_t len);

#endif /* BGL_DICTIONARY_H */
