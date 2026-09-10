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

// data manipulation

BGL_API void bgl_vec_push_back(BglVector* vec, void* item);
BGL_API void bgl_vec_pop_back(BglVector* vec);

#endif /** BGL_VECTOR_H */
