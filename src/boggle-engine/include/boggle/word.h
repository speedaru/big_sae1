#ifndef BGL_WORD_H
#define BGL_WORD_H

// a grid cell holds one letter or a pair of letters (ex: QU)
#define BGL_LETTER_MAX_LEN 2

// null terminated
typedef struct {
    char letters[BGL_LETTER_MAX_LEN + 1];
} BglLetter;

typedef struct {
    BglLetter letter;
    int weight; // frequency of this letter when generating a grid
} BglLetterFreq;

#endif /* BGL_WORD_H */
