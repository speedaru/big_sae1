#ifndef BOGGLE_DICTIONARY_H
#define BOGGLE_DICTIONARY_H

#include <stdbool.h>

#include "boggle/export.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Opaque handle: a weighted word dictionary (trie-backed), typically
 * produced by the L1 bis module and loaded from a file. Internals are
 * not exposed so the underlying structure can change without breaking
 * callers (the CLI, or the L3 web server via FFI). */
typedef struct BoggleDictionary BoggleDictionary;

BOGGLE_API BoggleDictionary *boggle_dictionary_load(const char *path);

BOGGLE_API void boggle_dictionary_destroy(BoggleDictionary *dict);

BOGGLE_API bool boggle_dictionary_contains(const BoggleDictionary *dict, const char *word);

BOGGLE_API bool boggle_dictionary_has_prefix(const BoggleDictionary *dict, const char *prefix);

BOGGLE_API double boggle_dictionary_word_weight(const BoggleDictionary *dict, const char *word);

#ifdef __cplusplus
}
#endif

#endif /* BOGGLE_DICTIONARY_H */
