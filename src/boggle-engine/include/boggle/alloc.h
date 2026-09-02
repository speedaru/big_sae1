#ifndef BGL_ALLOC_H
#define BGL_ALLOC_H

#include <stddef.h>
#include <stdlib.h>

#include "boggle/export.h"

/* tracked allocation functions, prefer BGL_MALLOC/BGL_CALLOC/
 * BGL_REALLOC/BGL_FREE macros */
BGL_API void* bgl_alloc_malloc(size_t size);
BGL_API void* bgl_alloc_calloc(size_t count, size_t size);
BGL_API void* bgl_alloc_realloc(void* ptr, size_t new_size);
BGL_API void bgl_alloc_free(void* ptr);

BGL_API size_t bgl_alloc_bytes_allocated(void);
BGL_API size_t bgl_alloc_allocation_count(void);
BGL_API void bgl_alloc_reset_stats(void);

// when BGL_HOOK_ALLOC defined it hooks these alloc/free macros to track the allocated memory
#ifdef BGL_HOOK_ALLOC
    # define BGL_MALLOC(size)        bgl_alloc_malloc(size)
    # define BGL_CALLOC(count, size) bgl_alloc_calloc(count, size)
    # define BGL_REALLOC(ptr, size)  bgl_alloc_realloc(ptr, size)
    # define BGL_FREE(ptr)           bgl_alloc_free(ptr)
#else
    # define BGL_MALLOC(size)        malloc(size)
    # define BGL_CALLOC(count, size) calloc(count, size)
    # define BGL_REALLOC(ptr, size)  realloc(ptr, size)
    # define BGL_FREE(ptr)           free(ptr)
#endif

#endif /* BGL_ALLOC_H */
