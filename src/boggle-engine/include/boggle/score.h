#ifndef BGL_SCORE_H
#define BGL_SCORE_H

#include "boggle/export.h"
#include "boggle/solver.h"

typedef enum {
    BGL_SCORE_STANDARD, // classic boggle points scale with word length
    BGL_SCORE_WEIGHTED, // points derived from the word's dictionary weight
    // BGL_SCORE_CUSTOM // caller-supplied compute function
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

BGL_API int bgl_score_word_list(const BglScorePolicy* policy, const BglWordList* words);

#endif /* BGL_SCORE_H */
