#include <boggle/parse.h>

#include <stdio.h>

static int g_failures = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_failures++; \
        } \
    } while (0)

static void test_valid_numbers(void) {
    int value = -1;

    CHECK(bgl_parse_uint("0", &value) && value == 0);
    CHECK(bgl_parse_uint("4", &value) && value == 4);
    CHECK(bgl_parse_uint("0042", &value) && value == 42);
    CHECK(bgl_parse_uint("2147483647", &value) && value == 2147483647);
}

static void test_invalid_numbers(void) {
    int value = 7;

    CHECK(!bgl_parse_uint("", &value));
    CHECK(!bgl_parse_uint("-4", &value));
    CHECK(!bgl_parse_uint("+4", &value));
    CHECK(!bgl_parse_uint(" 4", &value));
    CHECK(!bgl_parse_uint("4 ", &value));
    CHECK(!bgl_parse_uint("4x", &value));
    CHECK(!bgl_parse_uint("x4", &value));
    CHECK(!bgl_parse_uint("4.5", &value));
    CHECK(!bgl_parse_uint("2147483648", &value));
    CHECK(!bgl_parse_uint("99999999999999999999", &value));
    CHECK(!bgl_parse_uint(NULL, &value));
    CHECK(!bgl_parse_uint("4", NULL));

    // a failed parse must not touch the output
    CHECK(value == 7);
}

int main(void) {
    test_valid_numbers();
    test_invalid_numbers();

    if (g_failures == 0) {
        printf("all parse tests passed\n");
    } else {
        fprintf(stderr, "%d parse test(s) failed\n", g_failures);
    }

    return g_failures == 0 ? 0 : 1;
}
