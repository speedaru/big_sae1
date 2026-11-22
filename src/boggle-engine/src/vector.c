#include <boggle/vector.h>
#include <assert.h>
#include <string.h>

#include <boggle/alloc.h>
#include <boggle/log.h>

#define ASSERT_VEC_VALID(vec) assert(vec && vec->items && vec->capacity)

#define VEC_NEXT(vec, it) ((char*)(it) + (vec)->itemSize)

static bool vec_needs_grow(const BglVector* vec);

/**
 * @return new pointer to items, NULL if failed to realloc
 */
static void* vec_grow(BglVector* vec);


BglVector bgl_vec_create(size_t itemSize, size_t capacity) {
    assert(capacity != 0);

    void* data = BGL_MALLOC(itemSize * capacity);
    if (!data) {
        BGL_LOG_E("failed to allocate %zu bytes for vector", itemSize * capacity);
        return (BglVector){ 0, 0, 0, 0 };
    }

    BGL_LOG_T("initialized vector, capacity %zu", capacity);
    return (BglVector) {
        .itemSize = itemSize,
        .items = data,
        .capacity = capacity,
        .size = 0
    };
}

void bgl_vec_destroy(BglVector* vec) {
    ASSERT_VEC_VALID(vec);
    if (!vec->items || !vec->capacity) {
        BGL_LOG_W("cant destroy vector with no capacity");
        return;
    }

    BGL_FREE(vec->items);
    vec->itemSize = 0;
    vec->items = NULL;
    vec->capacity = 0;
    vec->size = 0;
}

bool bgl_vec_valid(const BglVector* vec) {
    return vec && vec->items && vec->capacity;
}

void* bgl_vec_front(const BglVector* vec) {
    ASSERT_VEC_VALID(vec);
    if (vec->size == 0) {
        BGL_LOG_W("trying to read vector back but size is 0");
        return NULL;
    }

    return vec->items;
}

void* bgl_vec_back(const BglVector* vec) {
    ASSERT_VEC_VALID(vec);
    if (vec->size == 0) {
        BGL_LOG_W("trying to read vector back but size is 0");
        return NULL;
    }

    return (char*)vec->items + (vec->size - 1) * vec->itemSize;
}

void* bgl_vec_at(const BglVector* vec, size_t idx) {
    ASSERT_VEC_VALID(vec);
    if (idx >= vec->size) {
        BGL_LOG_E("trying to access vector out of bounds");
        return NULL;
    }

    return (char*)vec->items + idx * vec->itemSize;
}

void* bgl_vec_begin(const BglVector* vec) {
    ASSERT_VEC_VALID(vec);
    return vec->items;
}

void* bgl_vec_end(const BglVector* vec) {
    ASSERT_VEC_VALID(vec);
    return (char*)vec->items + vec->size * vec->itemSize;
}

void* bgl_vec_find(const BglVector* vec, const void* target, BglVecEquals compare) {
    ASSERT_VEC_VALID(vec);
    const void* end = bgl_vec_end(vec);
    for (void* it = bgl_vec_begin(vec); it < end; it = VEC_NEXT(vec, it)) {
        if (compare(vec, target, it)) {
            return it;
        }
    }
    return NULL;
}

bool bgl_vec_cmp_bytes(const BglVector* vec, const void* target, const void* item) {
    return !memcmp(target, item, vec->itemSize);
}

bool bgl_vec_push_back(BglVector* vec, void* item) {
    ASSERT_VEC_VALID(vec);
    if (vec_needs_grow(vec)) {
        if (!vec_grow(vec)) {
            // failed to grow
            return false;
        }
    }

    void* slot = (char*)vec->items + vec->size * vec->itemSize;
    memcpy(slot, item, vec->itemSize);
    vec->size++;
    return true;
}

bool bgl_vec_pop_back(BglVector* vec) { 
    ASSERT_VEC_VALID(vec);
    if (vec->size == 0) {
        BGL_LOG_W("trying to pop back vector but size is 0");
        return false;
    }

    vec->size--;
    return true;
}

static bool vec_needs_grow(const BglVector* vec) {
    return vec->size >= vec->capacity;
}

static void* vec_grow(BglVector* vec) {
    size_t newCapacity = vec->capacity * BGL_VEC_GROWTH_FACTOR;

    void* newItems = BGL_REALLOC(vec->items, vec->itemSize * newCapacity);
    if (!newItems) {
        BGL_LOG_E("failed to allocate %zu bytes for new items in word list", newCapacity);
        return NULL;
    }

    // update members
    vec->capacity = newCapacity;
    vec->items = newItems;

    return vec->items;
}
