#ifndef BGL_SCORE_H
#define BGL_SCORE_H

#include "boggle/export.h"
#include "boggle/solver.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BGL_SCORE_STANDARD, /* classic Boggle: points scale with word length */
    BGL_SCORE_WEIGHTED, /* points derived from the word's dictionary weight */
    BGL_SCORE_CUSTOM    /* caller-supplied compute function */
} BglScorePolicyKind;

typedef struct BglScorePolicy BglScorePolicy;

/* Computes the score of a single found word under a given policy. */
typedef int (*BglScoreFn)(const BglScorePolicy* policy, const BglFoundWord* word);

/* A scoring policy: a strategy (compute) plus whatever parameters it
 * needs (context), e.g. a length -> points table. Lets L1.4 support
 * several scoring policies without hardcoding one formula. */
struct BglScorePolicy {
    BglScorePolicyKind kind;
    BglScoreFn compute;
    void* context;
};

BGL_API BglScorePolicy bgl_score_policy_standard(void);

BGL_API BglScorePolicy bgl_score_policy_weighted(void);

BGL_API int bgl_score_word(const BglScorePolicy* policy, const BglFoundWord* word);

BGL_API int bgl_score_word_list(const BglScorePolicy* policy, const BglWordList* words);

#ifdef __cplusplus
}
#endif

#endif /* BGL_SCORE_H */
