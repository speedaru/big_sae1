#include "boggle/random.h"

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <time.h>

#include <boggle/alloc.h>
#include <boggle/log.h>

struct BglRandomWD {
    double* cumulative; // cumulative[i] = sum of weights[0..i]
    size_t count;
};

// PCG32 reference: https://www.pcg-random.org/download.html

#define BGL_PCG_MULTIPLIER 6364136223846793005ULL

void bgl_random_seed(BglRandom* rng, uint64_t seed, uint64_t sequence) {
    rng->state = 0U;
    rng->inc = (sequence << 1u) | 1u;
    bgl_random_next_u32(rng);
    rng->state += seed;
    bgl_random_next_u32(rng);
}

// fills out with bytes from the OS entropy source, returns false if there is none (Windows)
static bool random_read_os_entropy(void* out, size_t size) {
    FILE* file = fopen("/dev/urandom", "rb");
    if (!file) {
        return false;
    }

    size_t read = fread(out, 1, size, file);
    fclose(file);
    return read == size;
}

// weaker entropy: clock, time and addresses, plus a counter so two seeds in the same process differ
static void random_fallback_entropy(uint64_t out[2]) {
    static uint64_t counter = 0;
    counter++;

    uint64_t clock_entropy = (uint64_t)time(NULL);
#ifdef TIME_UTC
    struct timespec now;
    if (timespec_get(&now, TIME_UTC)) {
        clock_entropy ^= (uint64_t)now.tv_nsec << 32;
    }
#endif
    clock_entropy ^= (uint64_t)clock();

    uint64_t address_entropy = (uint64_t)(uintptr_t)&counter ^ (uint64_t)(uintptr_t)out;
    out[0] = clock_entropy ^ (address_entropy * BGL_PCG_MULTIPLIER);
    out[1] = address_entropy ^ (counter * BGL_PCG_MULTIPLIER);
}

void bgl_random_seed_auto(BglRandom* rng) {
    uint64_t entropy[2];
    if (!random_read_os_entropy(entropy, sizeof(entropy))) {
        random_fallback_entropy(entropy);
    }
    bgl_random_seed(rng, entropy[0], entropy[1]);
}

uint32_t bgl_random_next_u32(BglRandom* rng) {
    uint64_t old_state = rng->state;
    rng->state = old_state * BGL_PCG_MULTIPLIER + rng->inc;

    uint32_t xorshifted = (uint32_t)(((old_state >> 18u) ^ old_state) >> 27u);
    uint32_t rot = (uint32_t)(old_state >> 59u);
    return (xorshifted >> rot) | (xorshifted << ((-rot) & 31));
}

double bgl_random_next_double(BglRandom* rng) {
    // 53 significant bits for double mantissa
    uint64_t hi = bgl_random_next_u32(rng);
    uint64_t lo = bgl_random_next_u32(rng) >> 11; // 21 bits
    uint64_t bits53 = (hi << 21) | lo;
    return (double)bits53 / (double)(1ULL << 53);
}

int bgl_random_range(BglRandom* rng, int min, int max) {
    uint32_t range = (uint32_t)(max - min) + 1u;
    if (range == 0u) {
        // min max is full int32 range
        return (int)bgl_random_next_u32(rng);
    }

    return min + (int)(bgl_random_next_u32(rng) % range);
}

// weighted distribution

BglRandomWD* bgl_random_wd_create(const double* weights, size_t count) {
    if (weights == NULL || count == 0) {
        return NULL;
    }

    double* cumulative = (double*)BGL_MALLOC(count * sizeof(double));
    if (cumulative == NULL) {
        return NULL;
    }

    double running_total = 0.0;
    for (size_t i = 0; i < count; i++) {
        double weight = weights[i];
        if (!(weight > 0.0) || !isfinite(weight)) {
            BGL_FREE(cumulative);
            return NULL;
        }
        running_total += weight;
        cumulative[i] = running_total;
    }

    BglRandomWD* wd = (BglRandomWD*)BGL_MALLOC(sizeof(BglRandomWD));
    if (wd == NULL) {
        BGL_FREE(cumulative);
        return NULL;
    }

    wd->cumulative = cumulative;
    wd->count = count;

    BGL_LOG_T("created random weighted distribution with %zu weights", count);
    return wd;
}

void bgl_random_wd_destroy(BglRandomWD* wd) {
    if (!wd) {
        return;
    }
    BGL_FREE(wd->cumulative);
    BGL_FREE(wd);
    BGL_LOG_T("destroyed random weighted distribution");
}

size_t bgl_random_wd_next(const BglRandomWD* wd, BglRandom* rng) {
    double total = wd->cumulative[wd->count - 1];
    double target = bgl_random_next_double(rng) * total;

    // binary search for the first cumulative weight strictly greater than target
    size_t min = 0;
    size_t max = wd->count - 1; // inclusive index
    while (min < max) {
        size_t mid = min + (max - min) / 2;
        if (wd->cumulative[mid] > target) {
            max = mid;
        }
        else {
            min = mid + 1;
        }
    }

    return min;
}
