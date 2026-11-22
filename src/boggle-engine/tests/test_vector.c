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

    int front = *(int*)bgl_vec_front(&vec);
    int back = *(int*)bgl_vec_back(&vec);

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

    int back = *(int*)bgl_vec_back(&vec);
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

static void test_push_back_and_pop_back_report_success(void) {
    BglVector vec = bgl_vec_create(sizeof(int), 1);

    int a = 1, b = 2;
    CHECK(bgl_vec_push_back(&vec, &a));
    CHECK(bgl_vec_push_back(&vec, &b)); /* grows past the capacity */
    CHECK(bgl_vec_pop_back(&vec));
    CHECK(bgl_vec_pop_back(&vec));
    CHECK(!bgl_vec_pop_back(&vec)); /* already empty */
    CHECK(vec.size == 0);

    bgl_vec_destroy(&vec);
}

static void test_find_returns_the_matching_item(void) {
    BglVector vec = bgl_vec_create(sizeof(int), 2);

    for (int i = 0; i < 6; i++) {
        int value = i * 10;
        bgl_vec_push_back(&vec, &value);
    }

    int target = 30;
    int* found = bgl_vec_find(&vec, &target, bgl_vec_cmp_bytes);
    CHECK(found == (int*)vec.items + 3); /* a pointer into the vector, not a copy */
    CHECK(found != NULL && *found == 30);

    int first = 0;
    CHECK(bgl_vec_find(&vec, &first, bgl_vec_cmp_bytes) == vec.items);

    int last = 50;
    CHECK(bgl_vec_find(&vec, &last, bgl_vec_cmp_bytes) == (int*)vec.items + 5);

    bgl_vec_destroy(&vec);
}

static void test_find_returns_null_when_absent(void) {
    BglVector vec = bgl_vec_create(sizeof(int), 4);

    int missing = 7;
    CHECK(bgl_vec_find(&vec, &missing, bgl_vec_cmp_bytes) == NULL); /* empty vector */

    int value = 1;
    bgl_vec_push_back(&vec, &value);
    CHECK(bgl_vec_find(&vec, &missing, bgl_vec_cmp_bytes) == NULL);

    /* a popped item is no longer part of the vector */
    bgl_vec_push_back(&vec, &missing);
    bgl_vec_pop_back(&vec);
    CHECK(bgl_vec_find(&vec, &missing, bgl_vec_cmp_bytes) == NULL);

    bgl_vec_destroy(&vec);
}

typedef struct {
    char letter;
    double weight;
} FindItem;

/* items with padding: only the letter counts, the weight is ignored */
static bool find_item_same_letter(const BglVector* vec, const void* target, const void* item) {
    (void)vec;
    return ((const FindItem*)target)->letter == ((const FindItem*)item)->letter;
}

static void test_find_with_custom_compare(void) {
    BglVector vec = bgl_vec_create(sizeof(FindItem), 2);

    FindItem items[] = { { 'a', 0.5 }, { 'b', 1.0 }, { 'c', 1.5 } };
    for (size_t i = 0; i < 3; i++) {
        bgl_vec_push_back(&vec, &items[i]);
    }

    FindItem target = { 'b', 99.0 }; /* different weight, same letter */
    FindItem* found = bgl_vec_find(&vec, &target, find_item_same_letter);
    CHECK(found == (FindItem*)vec.items + 1);
    CHECK(found != NULL && found->weight == 1.0);

    FindItem absent = { 'z', 1.0 };
    CHECK(bgl_vec_find(&vec, &absent, find_item_same_letter) == NULL);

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
    test_push_back_and_pop_back_report_success();
    test_find_returns_the_matching_item();
    test_find_returns_null_when_absent();
    test_find_with_custom_compare();
    test_destroy_frees_everything();

    if (g_failures == 0) {
        printf("all vector tests passed\n");
        return 0;
    }

    fprintf(stderr, "%d vector test(s) failed\n", g_failures);
    return 1;
}
