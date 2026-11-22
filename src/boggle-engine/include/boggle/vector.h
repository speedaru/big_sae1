#ifndef BGL_VECTOR_H
#define BGL_VECTOR_H

#include <stddef.h>
#include <stdbool.h>

#include <boggle/export.h>

#define BGL_VEC_GROWTH_FACTOR 2.f

typedef struct {
    size_t itemSize; // size of a single element

    void* items;
    size_t capacity;
    size_t size;
} BglVector;

// checks if item == target
typedef bool(*BglVecEquals)(const BglVector* vec, const void* target, const void* item);

// constructors

BGL_API BglVector bgl_vec_create(size_t itemSize, size_t capacity);
BGL_API void bgl_vec_destroy(BglVector* vec);

// accesors

BGL_API bool bgl_vec_valid(const BglVector* vec);

BGL_API void* bgl_vec_front(const BglVector* vec);
BGL_API void* bgl_vec_back(const BglVector* vec);
BGL_API void* bgl_vec_at(const BglVector* vec, size_t idx);

BGL_API void* bgl_vec_begin(const BglVector* vec);
BGL_API void* bgl_vec_end(const BglVector* vec);

BGL_API void* bgl_vec_find(const BglVector* vec, const void* target, BglVecEquals compare);

// compares raw bytes, not safe for items with padding
BGL_API bool bgl_vec_cmp_bytes(const BglVector* vec, const void* target, const void* item);

// data manipulation

BGL_API bool bgl_vec_push_back(BglVector* vec, void* item);
BGL_API bool bgl_vec_pop_back(BglVector* vec);

#endif /** BGL_VECTOR_H */
