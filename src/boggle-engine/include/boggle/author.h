#ifndef BGL_AUTHOR_H
#define BGL_AUTHOR_H

#include <stdbool.h>

#include <boggle/export.h>

// true if program was called with just "author"
BGL_API bool bgl_author_requested(int argc, const char** argv);

BGL_API void bgl_author_print(void);

#endif /* BGL_AUTHOR_H */
