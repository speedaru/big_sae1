#include <boggle/score.h>
#include <boggle/grid.h>

// score values for word length
static const int s_standardTable[BGL_PATH_MAX_LENGTH] = { 0, 0, 1, 1, 2, 3, 5, 11 };

#define MAX_STD_SCORE_IDX (BGL_PATH_MAX_LENGTH - 1)

static int score_compute_standard(const BglFoundWord* word);
static int score_compute_weighted(const BglFoundWord* word);

// statically defined score policy implementations
static const BglScorePolicy s_scoreStandard = {
    .kind = BGL_SCORE_STANDARD,
    .compute = score_compute_standard,
};

static const BglScorePolicy s_scoreWeighted = {
    .kind = BGL_SCORE_WEIGHTED,
    .compute = score_compute_weighted,
};


const BglScorePolicy* bgl_score_policy(BglScorePolicyKind kind) {
    switch (kind) {
        case BGL_SCORE_STANDARD:
            return &s_scoreStandard;
        case BGL_SCORE_WEIGHTED:
            return &s_scoreWeighted;
    }

    return NULL;
}

int bgl_score_word(const BglScorePolicy* policy, const BglFoundWord* word) {
    return policy->compute(word);
}

int bgl_score_words(const BglScorePolicy* policy, const BglVector* words) {
    int score = 0;

    for (const BglFoundWord* it = bgl_vec_begin(words); it < (const BglFoundWord*)bgl_vec_end(words); it++) {
        score += policy->compute(it);
    }

    return score;
}

static int score_compute_standard(const BglFoundWord* word) {
    const size_t wordLen = word->path.length;
    if (wordLen == 0) {
        return 0;
    }
    
    size_t wordIdx = wordLen - 1;
    if (wordIdx > MAX_STD_SCORE_IDX) {
        wordIdx = MAX_STD_SCORE_IDX;
    }

    return s_standardTable[wordIdx];
}

static int score_compute_weighted(const BglFoundWord* word) {
    int standardVal = score_compute_standard(word);
    return standardVal * word->weight;
}
