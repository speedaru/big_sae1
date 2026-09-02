#include "boggle/alloc.h"

#include <stdint.h>
#include <string.h>

static size_t s_bytes_allocated = 0;
static size_t s_allocation_count = 0;

// metadata to track block size like malloc
typedef struct {
    size_t size;
} BglAllocHeader;

static BglAllocHeader* header_of(void* ptr) {
    return ((BglAllocHeader*)ptr) - 1;
}

void* bgl_alloc_malloc(size_t size) {
    if (size > SIZE_MAX - sizeof(BglAllocHeader)) {
        return NULL;
    }

    BglAllocHeader* header = (BglAllocHeader*)malloc(sizeof(BglAllocHeader) + size);
    if (header == NULL) {
        return NULL;
    }

    header->size = size;
    s_bytes_allocated += size;
    s_allocation_count++;
    return header + 1;
}

void* bgl_alloc_calloc(size_t count, size_t size) {
    if (count != 0 && size > SIZE_MAX / count) {
        return NULL;
    }

    size_t total = count * size;
    void* ptr = bgl_alloc_malloc(total);
    if (ptr != NULL) {
        memset(ptr, 0, total);
    }
    return ptr;
}

void* bgl_alloc_realloc(void* ptr, size_t new_size) {
    if (ptr == NULL) {
        return bgl_alloc_malloc(new_size);
    }
    if (new_size > SIZE_MAX - sizeof(BglAllocHeader)) {
        return NULL;
    }

    BglAllocHeader* old_header = header_of(ptr);
    size_t old_size = old_header->size;

    BglAllocHeader* new_header = (BglAllocHeader*)realloc(old_header, sizeof(BglAllocHeader) + new_size);
    if (new_header == NULL) {
        return NULL;
    }

    new_header->size = new_size;
    if (new_size >= old_size) {
        s_bytes_allocated += (new_size - old_size);
    } else {
        s_bytes_allocated -= (old_size - new_size);
    }

    return new_header + 1;
}

void bgl_alloc_free(void* ptr) {
    if (ptr == NULL) {
        return;
    }

    BglAllocHeader* header = header_of(ptr);
    s_bytes_allocated -= header->size;
    s_allocation_count--;
    free(header);
}

size_t bgl_alloc_bytes_allocated(void) {
    return s_bytes_allocated;
}

size_t bgl_alloc_allocation_count(void) {
    return s_allocation_count;
}

void bgl_alloc_reset_stats(void) {
    s_bytes_allocated = 0;
    s_allocation_count = 0;
}
