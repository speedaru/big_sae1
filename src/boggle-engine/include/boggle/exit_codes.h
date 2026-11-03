#ifndef BGL_EXIT_CODES_H
#define BGL_EXIT_CODES_H

// exit codes of the executables
typedef enum {
    BGL_EXIT_OK = 0,

    // normal
    BGL_EXIT_WORD_NOT_IN_GRID = 1, // grid_path
    BGL_EXIT_WORD_IS_PREFIX = 1, // dictionnary_lookup
    BGL_EXIT_WORD_NOT_IN_DICT = 2, // dictionnary_lookup

    // anomalies
    BGL_EXIT_BAD_ARGS = 254,
    BGL_EXIT_FILE_ERROR = 255,
    BGL_EXIT_AUTHOR = 255,
} BglExit;

#endif /* BGL_EXIT_CODES_H */
