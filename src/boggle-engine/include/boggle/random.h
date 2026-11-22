#ifndef BGL_RANDOM_H
#define BGL_RANDOM_H

#include <stddef.h>
#include <stdint.h>

#include "boggle/export.h"

/* PCG32 generator state (pcg-random.org) better than libc rand()/random() */
typedef struct {
    uint64_t state;
    uint64_t inc;
} BglRandom;

/* seeds the generator deterministically */
BGL_API void bgl_random_seed(BglRandom* rng, uint64_t seed, uint64_t sequence);

/* seeds the generator from /dev/urandom, or from the clock and addresses when it is not available */
BGL_API void bgl_random_seed_auto(BglRandom* rng);

/* next uniformly distributed 32-bit value */
BGL_API uint32_t bgl_random_next_u32(BglRandom* rng);

/* uniform double in [0, 1) */
BGL_API double bgl_random_next_double(BglRandom* rng);

/* returns fair random value in range */
BGL_API int bgl_random_range(BglRandom* rng, int min, int max);

/* weighted distribution */

/* opaque handle */
typedef struct BglRandomWD BglRandomWD;

/**
 * @brief builds a weighted distribution over count items
 * @return NULL on failure
 */
BGL_API BglRandomWD* bgl_random_wd_create(const double* weights, size_t count);

BGL_API void bgl_random_wd_destroy(BglRandomWD* wd);

/* picks random index based on weights */
BGL_API size_t bgl_random_wd_next(const BglRandomWD* wd, BglRandom* rng);

#endif /* BGL_RANDOM_H */
