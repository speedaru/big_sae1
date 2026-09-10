#include <boggle/vector.h>

#include <stdio.h>

#include <boggle/alloc.h>

static int g_failures = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_failures++; \
        } \
    } while (0)

static void test_create_is_empty(void) {
    BglVector vec = bgl_vec_create(sizeof(int), 4);

    CHECK(vec.items != NULL);
    CHECK(vec.itemSize == sizeof(int));
    CHECK(vec.capacity == 4);
    CHECK(vec.size == 0);

    bgl_vec_destroy(&vec);
}

static void test_push_back_keeps_order(void) {
    BglVector vec = bgl_vec_create(sizeof(int), 4);

    for (int i = 0; i < 4; i++) {
        bgl_vec_push_back(&vec, &i);
    }

    CHECK(vec.size == 4);
    for (int i = 0; i < 4; i++) {
        CHECK(((int*)vec.items)[i] == i);
    }

    bgl_vec_destroy(&vec);
}

/* pushing past the initial capacity must grow the buffer without losing or
 * corrupting the items that were already there */
static void test_push_back_grows_past_capacity(void) {
    BglVector vec = bgl_vec_create(sizeof(int), 2);

    for (int i = 0; i < 10; i++) {
        bgl_vec_push_back(&vec, &i);
    }

    CHECK(vec.size == 10);
    CHECK(vec.capacity >= 10);
    for (int i = 0; i < 10; i++) {
        CHECK(((int*)vec.items)[i] == i);
    }

    bgl_vec_destroy(&vec);
}

static void test_front_and_back(void) {
    BglVector vec = bgl_vec_create(sizeof(int), 4);

    int a = 10, b = 20, c = 30;
    bgl_vec_push_back(&vec, &a);
    bgl_vec_push_back(&vec, &b);
    bgl_vec_push_back(&vec, &c);

    int front, back;
    bgl_vec_front(&vec, &front);
    bgl_vec_back(&vec, &back);

    CHECK(front == a);
    CHECK(back == c); /* last pushed item, not one past it */

    bgl_vec_destroy(&vec);
}

static void test_pop_back(void) {
    BglVector vec = bgl_vec_create(sizeof(int), 4);

    int a = 1, b = 2, c = 3;
    bgl_vec_push_back(&vec, &a);
    bgl_vec_push_back(&vec, &b);
    bgl_vec_push_back(&vec, &c);

    bgl_vec_pop_back(&vec);
    CHECK(vec.size == 2);

    int back;
    bgl_vec_back(&vec, &back);
    CHECK(back == b); /* c was popped, b is now last */

    bgl_vec_destroy(&vec);
}

static void test_struct_items(void) {
    typedef struct {
        char letter;
        double weight;
    } Item;

    BglVector vec = bgl_vec_create(sizeof(Item), 2);

    Item items[] = { { 'a', 0.5 }, { 'b', 1.0 }, { 'c', 1.5 } };
    for (size_t i = 0; i < 3; i++) {
        bgl_vec_push_back(&vec, &items[i]);
    }

    CHECK(vec.size == 3);
    for (size_t i = 0; i < 3; i++) {
        Item* got = (Item*)vec.items + i;
        CHECK(got->letter == items[i].letter);
        CHECK(got->weight == items[i].weight);
    }

    bgl_vec_destroy(&vec);
}

/* Only meaningful in a Debug build, where boggle_cli/tests define
 * BGL_HOOK_ALLOC so BGL_MALLOC/BGL_FREE route through the tracked
 * allocator. In Release this trivially passes (0 == 0). */
static void test_destroy_frees_everything(void) {
    size_t before = bgl_alloc_bytes_allocated();

    BglVector vec = bgl_vec_create(sizeof(int), 2);
    for (int i = 0; i < 10; i++) {
        bgl_vec_push_back(&vec, &i);
    }
    bgl_vec_destroy(&vec);

    size_t after = bgl_alloc_bytes_allocated();
    CHECK(after == before);
}

int main(void) {
    test_create_is_empty();
    test_push_back_keeps_order();
    test_push_back_grows_past_capacity();
    test_front_and_back();
    test_pop_back();
    test_struct_items();
    test_destroy_frees_everything();

    if (g_failures == 0) {
        printf("all vector tests passed\n");
        return 0;
    }

    fprintf(stderr, "%d vector test(s) failed\n", g_failures);
    return 1;
}
