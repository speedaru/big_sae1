#ifndef BGL_FREQUENCY_H
#define BGL_FREQUENCY_H

#include <stddef.h>
#include <stdbool.h>

#include <boggle/export.h>
#include <boggle/vector.h>
#include <boggle/word.h>

/**
 * @brief parses a frequency file content, one "LETTERS WEIGHT" entry per line
 * blank lines and lines starting with # are skipped, letters are stored in uppercase
 *
 * @param out vector of BglLetterFreq, gets the new entries appended
 * @return false on any invalid line (logged with its line number), out is left unchanged
 */
BGL_API bool bgl_freq_parse(const char* buff, size_t length, BglVector* out);

// returns a vector of BglLetterFreq, invalid on failure (see bgl_vec_valid)
BGL_API BglVector bgl_freq_file_parse(const char* path);

#endif /* BGL_FREQUENCY_H */
