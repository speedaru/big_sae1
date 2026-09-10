#ifndef BGL_GRID_PARSER_H
#define BGL_GRID_PARSER_H

#include <boggle/export.h>
#include <boggle/grid.h>

/**
 * @brief parse a grid file, format:
 * ABCD
 * EFGH
 */
BGL_API BglGrid* bgl_grid_parser_parse(const char* gridFile);

#endif /* BGL_GRID_PARSER_H */
