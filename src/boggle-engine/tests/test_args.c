#include "../src/cli/args.h"

#include <stdio.h>
#include <string.h>

#include <boggle/alloc.h>

static int g_failures = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_failures++; \
        } \
    } while (0)

/* BGL_TEST_FIXTURES_DIR is injected by CMake as an absolute path */
#define FIXTURE(name) BGL_TEST_FIXTURES_DIR "/" name

static void test_generate_valid(void) {
    const char* argv[] = { "boggle_cli", "generate", "--rows", "4", "--cols", "5", "--freq", FIXTURE("freq_sample.txt") };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(cli_parse_args(argc, argv, &args));
    CHECK(args != NULL);
    if (!args) {
        return;
    }

    CHECK(args->mode == CLI_MODE_GENERATE);

    const CliArg* rows = cli_get_arg(args, CLI_ARG_ROWS);
    const CliArg* cols = cli_get_arg(args, CLI_ARG_COLS);
    const CliArg* freq = cli_get_arg(args, CLI_ARG_FREQ);

    CHECK(rows != NULL && rows->rows.count == 4);
    CHECK(cols != NULL && cols->cols.count == 5);
    CHECK(freq != NULL && !strcmp(freq->freq.path, FIXTURE("freq_sample.txt")));

    BGL_FREE(args);
}

static void test_validate_valid(void) {
    const char* argv[] = { "boggle_cli", "validate", "--grid", FIXTURE("freq_sample.txt"), "--dict", FIXTURE("dictionary_sample.txt"), "--word", "cat" };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(cli_parse_args(argc, argv, &args));
    CHECK(args != NULL);
    if (!args) {
        return;
    }

    CHECK(args->mode == CLI_MODE_VALIDATE);
    const CliArg* word = cli_get_arg(args, CLI_ARG_WORD);
    CHECK(word != NULL && !strcmp(word->word.word, "cat"));

    BGL_FREE(args);
}

static void test_solve_valid_with_policy(void) {
    const char* argv[] = { "boggle_cli", "solve", "--grid", FIXTURE("freq_sample.txt"), "--dict", FIXTURE("dictionary_sample.txt"), "--policy", "weighted" };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(cli_parse_args(argc, argv, &args));
    CHECK(args != NULL);
    if (!args) {
        return;
    }

    const CliArg* policy = cli_get_arg(args, CLI_ARG_POLICY);
    CHECK(policy != NULL && policy->policy.policy == BGL_SCORE_WEIGHTED);

    BGL_FREE(args);
}

static void test_play_valid(void) {
    const char* argv[] = {
        "boggle_cli", "play",
        "--rows", "4", "--cols", "4",
        "--freq", FIXTURE("freq_sample.txt"),
        "--dict", FIXTURE("dictionary_sample.txt"),
        "--policy", "standard"
    };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(cli_parse_args(argc, argv, &args));
    CHECK(args != NULL);
    if (args) {
        BGL_FREE(args);
    }
}

static void test_unknown_mode_fails(void) {
    const char* argv[] = { "boggle_cli", "frobnicate" };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(!cli_parse_args(argc, argv, &args));
    CHECK(args == NULL);
}

static void test_too_few_args_fails(void) {
    const char* argv[] = { "boggle_cli" };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(!cli_parse_args(argc, argv, &args));
}

static void test_null_out_fails(void) {
    const char* argv[] = { "boggle_cli", "generate", "--rows", "4", "--cols", "4", "--freq", FIXTURE("freq_sample.txt") };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CHECK(!cli_parse_args(argc, argv, NULL));
}

static void test_missing_required_arg_fails(void) {
    /* generate needs --rows --cols --freq, --freq is missing here */
    const char* argv[] = { "boggle_cli", "generate", "--rows", "4", "--cols", "4" };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(!cli_parse_args(argc, argv, &args));
}

static void test_malformed_flag_fails(void) {
    /* single dash instead of double */
    const char* argv[] = { "boggle_cli", "generate", "-rows", "4", "--cols", "4", "--freq", FIXTURE("freq_sample.txt") };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(!cli_parse_args(argc, argv, &args));
}

static void test_invalid_int_value_fails(void) {
    const char* argv[] = { "boggle_cli", "generate", "--rows", "abc", "--cols", "4", "--freq", FIXTURE("freq_sample.txt") };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(!cli_parse_args(argc, argv, &args));
}

static void test_nonexistent_file_fails(void) {
    const char* argv[] = { "boggle_cli", "generate", "--rows", "4", "--cols", "4", "--freq", FIXTURE("does_not_exist.txt") };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(!cli_parse_args(argc, argv, &args));
}

static void test_invalid_policy_fails(void) {
    const char* argv[] = { "boggle_cli", "solve", "--grid", FIXTURE("freq_sample.txt"), "--dict", FIXTURE("dictionary_sample.txt"), "--policy", "bogus" };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(!cli_parse_args(argc, argv, &args));
}

static void test_duplicate_arg_fails(void) {
    const char* argv[] = { "boggle_cli", "generate", "--rows", "4", "--rows", "5", "--cols", "4", "--freq", FIXTURE("freq_sample.txt") };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(!cli_parse_args(argc, argv, &args));
}

static void test_get_arg_returns_null_when_absent(void) {
    const char* argv[] = { "boggle_cli", "generate", "--rows", "4", "--cols", "4", "--freq", FIXTURE("freq_sample.txt") };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(cli_parse_args(argc, argv, &args));
    if (!args) {
        return;
    }

    CHECK(cli_get_arg(args, CLI_ARG_WORD) == NULL);
    CHECK(cli_get_arg(args, CLI_ARG_POLICY) == NULL);

    BGL_FREE(args);
}

/* Only meaningful in a Debug build, where test_args defines BGL_HOOK_ALLOC
 * so BGL_MALLOC/BGL_FREE inside args.c route through the tracked allocator. */
static void test_successful_parse_does_not_leak(void) {
    size_t before = bgl_alloc_bytes_allocated();

    const char* argv[] = { "boggle_cli", "generate", "--rows", "4", "--cols", "4", "--freq", FIXTURE("freq_sample.txt") };
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(cli_parse_args(argc, argv, &args));
    if (args) {
        BGL_FREE(args);
    }

    size_t after = bgl_alloc_bytes_allocated();
    CHECK(after == before);
}

/* A rejected parse must not leave the CliArgs allocation dangling with no
 * way for the caller to free it (*out is only ever set on success). */
static void test_failed_parse_does_not_leak(void) {
    size_t before = bgl_alloc_bytes_allocated();

    const char* argv[] = { "boggle_cli", "generate", "--rows", "4", "--cols", "4" }; /* missing --freq */
    int argc = sizeof(argv) / sizeof(argv[0]);

    CliArgs* args = NULL;
    CHECK(!cli_parse_args(argc, argv, &args));
    CHECK(args == NULL);

    size_t after = bgl_alloc_bytes_allocated();
    CHECK(after == before);
}

int main(void) {
    test_generate_valid();
    test_validate_valid();
    test_solve_valid_with_policy();
    test_play_valid();
    test_unknown_mode_fails();
    test_too_few_args_fails();
    test_null_out_fails();
    test_missing_required_arg_fails();
    test_malformed_flag_fails();
    test_invalid_int_value_fails();
    test_nonexistent_file_fails();
    test_invalid_policy_fails();
    test_duplicate_arg_fails();
    test_get_arg_returns_null_when_absent();
    test_successful_parse_does_not_leak();
    test_failed_parse_does_not_leak();

    if (g_failures == 0) {
        printf("all args tests passed\n");
        return 0;
    }

    fprintf(stderr, "%d args test(s) failed\n", g_failures);
    return 1;
}
