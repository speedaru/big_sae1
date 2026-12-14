#ifndef BGL_DICTIONARY_H
#define BGL_DICTIONARY_H

#include <stddef.h>
#include <stdbool.h>

#include <boggle/export.h>

// opaque handle
typedef struct BglDictionary BglDictionary;

typedef enum {
    BGL_DICT_ON_DISK, // keeps the file open and reads each cell when needed
    BGL_DICT_IN_MEMORY, // reads every cell once when opening
} BglDictMode;

typedef enum {
    BGL_LOOKUP_ERROR,
    BGL_LOOKUP_ABSENT,
    BGL_LOOKUP_PREFIX, // not a word
    BGL_LOOKUP_WORD,
} BglLookup;

// reads a .txt dictionary and writes it as a .lex file
BGL_API bool bgl_dict_build(const char* txtPath, const char* lexPath);

BGL_API BglDictionary* bgl_dict_open(const char* lexPath, BglDictMode mode);

BGL_API void bgl_dict_close(BglDictionary* this);

// out_weight is optional
BGL_API BglLookup bgl_dict_lookup_cstr(const BglDictionary* this, const char* word, double* out_weight);
BGL_API BglLookup bgl_dict_lookup_str(const BglDictionary* this, const char* word, size_t len, double* out_weight);

#endif /* BGL_DICTIONARY_H */
