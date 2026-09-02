#ifndef BOGGLE_SCORE_H
#define BOGGLE_SCORE_H

#include "boggle/export.h"
#include "boggle/solver.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BOGGLE_SCORE_STANDARD, /* classic Boggle: points scale with word length */
    BOGGLE_SCORE_WEIGHTED, /* points derived from the word's dictionary weight */
    BOGGLE_SCORE_CUSTOM    /* caller-supplied compute function */
} BoggleScorePolicyKind;

typedef struct BoggleScorePolicy BoggleScorePolicy;

/* Computes the score of a single found word under a given policy. */
typedef int (*BoggleScoreFn)(const BoggleScorePolicy *policy, const BoggleFoundWord *word);

/* A scoring policy: a strategy (compute) plus whatever parameters it
 * needs (context), e.g. a length -> points table. Lets L1.4 support
 * several scoring policies without hardcoding one formula. */
struct BoggleScorePolicy {
    BoggleScorePolicyKind kind;
    BoggleScoreFn compute;
    void *context;
};

BOGGLE_API BoggleScorePolicy boggle_score_policy_standard(void);

BOGGLE_API BoggleScorePolicy boggle_score_policy_weighted(void);

BOGGLE_API int boggle_score_word(const BoggleScorePolicy *policy, const BoggleFoundWord *word);

BOGGLE_API int boggle_score_word_list(const BoggleScorePolicy *policy, const BoggleWordList *words);

#ifdef __cplusplus
}
#endif

#endif /* BOGGLE_SCORE_H */
