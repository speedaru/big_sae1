#include <boggle/tokenizer.h>
#include <string.h>
#include <assert.h>

#include <boggle/alloc.h>
#include <boggle/log.h>

typedef struct BglTokenizer {
    const char* bufferStart;
    const char* bufferEnd;

    const char* it;

    const char* delimiter; // non null-terminated
    size_t delimiterLen;
} BglTokenizer;

/**
 * @return end if not found
 */
static const char* tokenizer_find_next_token(const char* start, const char* end, const char* delimiter, size_t delimiterLen);

BglTokenizer* bgl_tokenizer_create(const char* buff, size_t len, const char* delimiter) {
    BglTokenizer* tokenizer = (BglTokenizer*)BGL_MALLOC(sizeof(BglTokenizer));
    if (!tokenizer) {
        BGL_LOG_E("failed to allocate %zu bytes for tokenizer", sizeof(BglTokenizer));
        return NULL;
    }

    size_t delimiterLen = strlen(delimiter);
    char* delimiterBuff = (char*)BGL_MALLOC(delimiterLen);
    if (!delimiterBuff) {
        BGL_LOG_E("failed to allocate %zu bytes for tokenizer", delimiterLen);
        BGL_FREE(tokenizer);
        return NULL;
    }

    // copy delimiter
    memcpy(delimiterBuff, delimiter, delimiterLen);

    *tokenizer = (BglTokenizer){
        .bufferStart = buff,
        .bufferEnd = buff + len,
        .it = buff,
        .delimiter = delimiterBuff,
        .delimiterLen = delimiterLen
    };

    BGL_LOG_T("created tokenizer with %zu chars buffer, delimiter of %zu chars", len, delimiterLen);
    return tokenizer;
}

void bgl_tokenizer_destroy(BglTokenizer* this) {
    assert(this);
    
    // free delimiter
    BGL_FREE((void*)this->delimiter);
    BGL_FREE(this);

    BGL_LOG_T("destroyed tokenizer");
}

bool bgl_tokenizer_finished(BglTokenizer* this) {
    return this->it >= this->bufferEnd;
}

bool bgl_tokenizer_next(BglTokenizer* this, BglToken* outToken) {
    assert(this);

    // find next delimiter or end
    const char* next = tokenizer_find_next_token(this->it, this->bufferEnd, this->delimiter, this->delimiterLen);
    *outToken = (BglToken){
        .start = this->it,
        .end = next
    };

    // update iterator
    this->it = next + this->delimiterLen;

    // current token has a valid length, and starts before end of buffer
    return outToken->end >= outToken->start && outToken->start < this->bufferEnd;
}

void bgl_tokenizer_reset(BglTokenizer* this) {
    this->it = this->bufferStart;
}

void bgl_tokenizer_swap(BglTokenizer* this, const char* newBuff, size_t len) {
    // swap buff and reset iterator
    this->bufferStart = newBuff;
    this->bufferEnd = newBuff + len;
    this->it = newBuff;
}


static const char* tokenizer_find_next_token(const char* start, const char* end, const char* delimiter, size_t delimiterLen) {
    for (const char* it = start; it < end - delimiterLen + 1; it++) {
        bool found = true;
        for (size_t i = 0; i < delimiterLen; i++) {
            if (it[i] != delimiter[i]) {
                found = false;
                break;
            }
        }
        
        if (found) {
            return it;
        }
    }

    return end;
}
