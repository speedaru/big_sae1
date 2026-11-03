#include <boggle/author.h>

#include <stdio.h>

static int g_failures = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_failures++; \
        } \
    } while (0)

static void test_requested_with_only_author_argument(void) {
    const char* argv[] = { "prog", "author" };
    CHECK(bgl_author_requested(2, argv));
}

static void test_not_requested_without_arguments(void) {
    const char* argv[] = { "prog" };
    CHECK(!bgl_author_requested(1, argv));
}

static void test_not_requested_with_another_argument(void) {
    const char* argv[] = { "prog", "OUI" };
    CHECK(!bgl_author_requested(2, argv));
}

/* extra arguments mean a normal call */
static void test_not_requested_with_extra_arguments(void) {
    const char* argv[] = { "prog", "author", "OUI" };
    CHECK(!bgl_author_requested(3, argv));
}

static void test_not_requested_is_case_sensitive(void) {
    const char* argv[] = { "prog", "AUTHOR" };
    CHECK(!bgl_author_requested(2, argv));
}

static void test_not_requested_with_null_argv(void) {
    CHECK(!bgl_author_requested(2, NULL));
}

int main(void) {
    test_requested_with_only_author_argument();
    test_not_requested_without_arguments();
    test_not_requested_with_another_argument();
    test_not_requested_with_extra_arguments();
    test_not_requested_is_case_sensitive();
    test_not_requested_with_null_argv();

    if (g_failures == 0) {
        printf("all author tests passed\n");
    } else {
        fprintf(stderr, "%d author test(s) failed\n", g_failures);
    }

    return g_failures == 0 ? 0 : 1;
}
