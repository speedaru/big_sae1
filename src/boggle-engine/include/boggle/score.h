#ifndef BGL_SCORE_H
#define BGL_SCORE_H

#include "boggle/export.h"
#include "boggle/solver.h"

typedef enum {
    BGL_SCORE_STANDARD, // classic boggle points scale with word length
    BGL_SCORE_WEIGHTED, // points derived from the word's dictionary weight
    // BGL_SCORE_CUSTOM // caller specified compute function
} BglScorePolicyKind;

typedef struct BglScorePolicy BglScorePolicy;

// function template to compute score
typedef int (*BglScoreFn)(const BglFoundWord* word);

struct BglScorePolicy {
    BglScorePolicyKind kind;
    BglScoreFn compute;
};

BGL_API const BglScorePolicy* bgl_score_policy(BglScorePolicyKind kind);

BGL_API int bgl_score_word(const BglScorePolicy* policy, const BglFoundWord* word);

BGL_API int bgl_score_words(const BglScorePolicy* policy, const BglVector* words);

// standard policy score, based on its length
BGL_API int bgl_score_cstr(const char* word);

// sum of bgl_score_cstr over count words
BGL_API int bgl_score_cstrs(const char** words, int count);

#endif /* BGL_SCORE_H */
