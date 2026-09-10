#ifndef BGL_FILE_PARSER_H
#define BGL_FILE_PARSER_H

#include <stdbool.h>
#include <stddef.h>

#include "boggle/export.h"

/**
 * @brief called once per successfully parsed "TOKEN WEIGHT" line
 * @param token not null-terminated, tokenLen chars long
 */
typedef void (*BglFileParserCallback)(const char* token, size_t tokenLen, double weight, void* userData);

/**
 * @brief parses a file made of "TOKEN WEIGHT" lines, one pair per line
 * blank lines and lines starting with # are skipped, invoking callback once per
 * successfully parsed line.
 *
 * @return false if the file couldn't be read
 */
BGL_API bool bgl_file_parser_parse_file(const char* path, BglFileParserCallback callback, void* userData);

#endif /* BGL_FILE_PARSER_H */
