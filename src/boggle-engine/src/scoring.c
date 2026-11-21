#include <boggle/score.h>
#include <boggle/grid.h>

#include <math.h>
#include <string.h>

// score values for word length
#define BGL_SCORE_TABLE_SIZE 8
static const int s_standardTable[BGL_SCORE_TABLE_SIZE] = { 0, 0, 1, 1, 2, 3, 5, 11 };

#define BGL_SCORE_MAX_IDX (BGL_SCORE_TABLE_SIZE - 1)

// standard policy points for a word of the given length
static int score_standard_for_length(size_t length);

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

int bgl_score_cstr(const char* word) {
    if (word == NULL) {
        return 0;
    }

    return score_standard_for_length(strlen(word));
}

int bgl_score_cstrs(const char** words, int count) {
    if (words == NULL) {
        return 0;
    }

    int score = 0;
    for (int i = 0; i < count; i++) {
        score += bgl_score_cstr(words[i]);
    }

    return score;
}

static int score_standard_for_length(size_t length) {
    if (length == 0) {
        return 0;
    }

    size_t idx = length - 1;
    if (idx > BGL_SCORE_MAX_IDX) {
        idx = BGL_SCORE_MAX_IDX;
    }

    return s_standardTable[idx];
}

static int score_compute_standard(const BglFoundWord* word) {
    return score_standard_for_length(strlen(word->word));
}

static int score_compute_weighted(const BglFoundWord* word) {
    int standardVal = score_compute_standard(word);
    return (int)round(standardVal * word->weight);
}
