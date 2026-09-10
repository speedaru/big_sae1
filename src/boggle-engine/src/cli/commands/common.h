#ifndef BGL_CLI_COMMANDS_COMMON_H
#define BGL_CLI_COMMANDS_COMMON_H

#include <boggle/grid.h>
#include <boggle/dictionary.h>
#include <boggle/vector.h>

/**
 * @brief builds a grid filled with random letters drawn from a frequency file
 * logs any failure, used by generate and play
 * @return NULL on failure
 */
BglGrid* cli_build_random_grid(int rows, int cols, const char* freqPath);

/**
 * @brief loads a grid from a text grid file, logging on failure.
 * used by validate and solve.
 * @return NULL on failure
 */
BglGrid* cli_load_grid(const char* gridPath);

/**
 * @brief loads a dictionary file, logging on failure.
 * used by validate, solve and play.
 * @return NULL on failure
 */
BglDictionary* cli_load_dict(const char* dictPath);

/**
 * @brief prints "(r, c) -> (r, c) -> ..." for a word's path, no trailing
 * newline. used by validate and solve.
 */
void cli_print_path(const BglPath* path);

// null-terminated copy of one word, null terminated, used by commands that need to remember
// a set of words like deduping player guesses or solver results in play
typedef char CliWordBuf[BGL_PATH_MAX_LENGTH + 1];

/**
 * @brief true if word is already present in words
 * @words BglVector of CliWordBuf
 */
bool cli_word_seen(const BglVector* words, const char* word, size_t len);

/**
 * @brief appends a copy of word to words ()
 * @words BglVector of CliWordBuf
 */
void cli_remember_word(BglVector* words, const char* word, size_t len);

#endif /* BGL_CLI_COMMANDS_COMMON_H */
