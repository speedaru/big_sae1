#include <boggle/random.h>

#include <stdbool.h>
#include <stdio.h>

static int g_failures = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_failures++; \
        } \
    } while (0)

#define DRAW_COUNT 8

static void draw(BglRandom* rng, uint32_t out[DRAW_COUNT]) {
    for (int i = 0; i < DRAW_COUNT; i++) {
        out[i] = bgl_random_next_u32(rng);
    }
}

static bool same_draws(const uint32_t a[DRAW_COUNT], const uint32_t b[DRAW_COUNT]) {
    for (int i = 0; i < DRAW_COUNT; i++) {
        if (a[i] != b[i]) {
            return false;
        }
    }
    return true;
}

static void test_same_seed_gives_same_sequence(void) {
    BglRandom a, b;
    bgl_random_seed(&a, 42, 54);
    bgl_random_seed(&b, 42, 54);

    uint32_t drawsA[DRAW_COUNT], drawsB[DRAW_COUNT];
    draw(&a, drawsA);
    draw(&b, drawsB);
    CHECK(same_draws(drawsA, drawsB));
}

static void test_different_seeds_give_different_sequences(void) {
    BglRandom a, b;
    bgl_random_seed(&a, 42, 54);
    bgl_random_seed(&b, 43, 54);

    uint32_t drawsA[DRAW_COUNT], drawsB[DRAW_COUNT];
    draw(&a, drawsA);
    draw(&b, drawsB);
    CHECK(!same_draws(drawsA, drawsB));
}

/* seeded back to back, in the same second and from the same stack slots: they must not repeat each other */
static void test_auto_seeds_in_a_row_differ(void) {
    BglRandom rngs[4];
    uint32_t draws[4][DRAW_COUNT];

    for (int i = 0; i < 4; i++) {
        bgl_random_seed_auto(&rngs[i]);
        draw(&rngs[i], draws[i]);
    }

    for (int i = 0; i < 4; i++) {
        for (int j = i + 1; j < 4; j++) {
            CHECK(!same_draws(draws[i], draws[j]));
        }
    }
}

static void test_auto_seed_is_usable(void) {
    BglRandom rng;
    bgl_random_seed_auto(&rng);

    for (int i = 0; i < 1000; i++) {
        int value = bgl_random_range(&rng, 3, 7);
        CHECK(value >= 3 && value <= 7);
        double unit = bgl_random_next_double(&rng);
        CHECK(unit >= 0.0 && unit < 1.0);
    }
}

int main(void) {
    test_same_seed_gives_same_sequence();
    test_different_seeds_give_different_sequences();
    test_auto_seeds_in_a_row_differ();
    test_auto_seed_is_usable();

    if (g_failures == 0) {
        printf("all random tests passed\n");
        return 0;
    }

    fprintf(stderr, "%d random test(s) failed\n", g_failures);
    return 1;
}
