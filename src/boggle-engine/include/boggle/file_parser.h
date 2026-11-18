#ifndef BGL_FILE_PARSER_H
#define BGL_FILE_PARSER_H

#include <stdbool.h>
#include <stddef.h>

#include "boggle/export.h"

/**
 * @brief called once per parsed line, weight is 1 if the line has no numeric weight
 * @param token not null-terminated, tokenLen chars long
 */
typedef void (*BglFileParserCallback)(const char* token, size_t tokenLen, double weight, void* userData);

/**
 * @brief parses a file made of "TOKEN [WEIGHT or comment]" lines
 * blank lines and lines starting with # or a space are skipped, invoking callback once per
 * parsed line.
 *
 * @return false if the file couldn't be read
 */
BGL_API bool bgl_file_parser_parse_file(const char* path, BglFileParserCallback callback, void* userData);

#endif /* BGL_FILE_PARSER_H */
