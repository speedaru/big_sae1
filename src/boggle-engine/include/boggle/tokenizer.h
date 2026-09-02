#ifndef BGL_TOKENIZER_H
#define BGL_TOKENIZER_H

#include <stdbool.h>
#include <stddef.h>

#include <boggle/export.h>

typedef struct BglTokenizer BglTokenizer;

typedef struct BglToken {
    const char* start;
    const char* end;
} BglToken;

/**
 * tokenizer doesn't own buffer, but owns a copy of the delimiter
 */
BGL_API BglTokenizer* bgl_tokenizer_create(const char* buff, size_t len, const char* delimiter);

BGL_API void bgl_tokenizer_destroy(BglTokenizer* this);

BGL_API bool bgl_tokenizer_finished(BglTokenizer* this);

/**
 * @brief returns next token
 * @return true if managed to get a token
 */
BGL_API bool bgl_tokenizer_next(BglTokenizer* this, BglToken* outToken);

/**
 * @brief resets internal iterator
 */
BGL_API void bgl_tokenizer_reset(BglTokenizer* this);

/**
 * @brief swaps the buffer on which its iterating (keeps same delimiter)
 */
BGL_API void bgl_tokenizer_swap(BglTokenizer* this, const char* newBuff, size_t len);

#endif /* BGL_TOKENIZER_H */
