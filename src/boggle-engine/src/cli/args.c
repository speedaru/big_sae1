#include "args.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include <boggle/log.h>
#include <boggle/alloc.h>
#include <boggle/io.h>

#define MIN_ARG_COUNT 2

static void print_help(const char* fmt, ...);
static CliMode parse_cli_mode(const char* str);

/**
 * @start pointer to first argument
 * @end pointer after last argument
 * @outArgs if not NULL gets filled with the parsed arguments
 * @outCount number of arguments (--arg)
 */
static bool parse_args(const char** start, const char** end, CliArg* outArgs, int* outCount);

/**
 * @brief checks if args contains the required arguments by cli mode
 */
static bool has_required_args(CliMode mode, const CliArgs* args);

/**
 * @brief parse arg string --arg, ensure valid len, stars with --
 */
static bool parse_arg(const char* str, CliArgType* out);

/**
 * @brief parse arg string --arg, ensure valid len, stars with --
 * @out arg string with trimmed --
 */
static bool parse_value(CliArgType type, const char* str, CliArg* out);


bool cli_parse_args(int argc, const char** argv, CliArgs** out) {
    // print help
    if (argc < MIN_ARG_COUNT || !out) {
        print_help(NULL);
        return false;
    }

    // get the CLI mode
    CliMode cliMode = parse_cli_mode(argv[1]);
    switch (cliMode) {
        case CLI_MODE_GENERATE:
            break;
        case CLI_MODE_VALIDATE:
            break;
        case CLI_MODE_SOLVE:
            break;
        case CLI_MODE_PLAY:
            break;
        case CLI_MODE_UNKNOWN:
            print_help("unknown CLI mode: %s", argv[1]);
            return false;
    }

    const char** firstArg = argv + 2;
    const char** endArgs = argv + argc;

    // calculate arg count
    int argCount = 0;
    if (!parse_args(firstArg, endArgs, NULL, &argCount)) {
        return false;
    }

    CliArgs* cliArgs = (CliArgs*)BGL_MALLOC(sizeof(CliArgs) + sizeof(CliArg) * argCount);
    if (!cliArgs) {
        BGL_LOG_E("failed to allocate CliArg struct with %d args", argCount);
        return false;
    }

    cliArgs->mode = cliMode;
    cliArgs->argCount = argCount;
    if (!parse_args(firstArg, endArgs, cliArgs->args, NULL)) {
        goto cleanup;
    }

    // ensure cli mode has all the required arguments
    if (!has_required_args(cliMode, cliArgs)) {
        print_help("insufficient arguments, %s requires more arguments", argv[1]);
        goto cleanup;
    }

    *out = cliArgs;
    return true;

cleanup:
    BGL_FREE(cliArgs);
    return false;
}

const CliArg* cli_get_arg(const CliArgs* args, CliArgType type) {
    for (const CliArg* it = args->args; it < args->args + args->argCount; it++) {
        if (it->type == type) {
            return it;
        }
    }

    // not found
    return NULL;
}

static void print_help(const char* fmt, ...) {
    // print optional message
    if (fmt) {
        va_list args;
        va_start(args, fmt);
        vprintf(fmt, args);
        printf("\n");
        va_end(args);
    }

    // print usage
    printf("invalid usage of boggle_cli correct usage:\n\
boggle_cli generate  --rows R --cols C --freq FREQ_FILE\n\
boggle_cli validate  --grid GRID_FILE --dict DICT_FILE --word WORD\n\
boggle_cli solve     --grid GRID_FILE --dict DICT_FILE [--policy standard|weighted]\n\
boggle_cli play      --rows R --cols C --freq FREQ_FILE --dict DICT_FILE [--policy standard|weighted]\n");
}

static CliMode parse_cli_mode(const char* str) {
    if (!strcmp(str, "generate")) {
        return CLI_MODE_GENERATE;
    }
    if (!strcmp(str, "validate")) {
        return CLI_MODE_VALIDATE;
    }
    if (!strcmp(str, "solve")) {
        return CLI_MODE_SOLVE;
    }
    if (!strcmp(str, "play")) {
        return CLI_MODE_PLAY;
    }

    return CLI_MODE_UNKNOWN;
}

static bool parse_args(const char** start, const char** end, CliArg* outArgs, int* outCount) {
    typedef enum {
        PARSING_ARG,
        PARSING_VAL,
    } ParserState;

    int argCount = 0;
    ParserState state = PARSING_ARG;
    CliArgType currentArgType = CLI_ARG_UNKNOWN;

    for (const char** it = start; it < end; it++) {
        const char* str = *it;

        // if string starts with -- its an argument otherwise its a value
        if (!strncmp(str, "--", 2)) {
            state = PARSING_ARG;
        }
        else {
            state = PARSING_VAL;
        }

        switch (state) {
            case PARSING_ARG:
                if (!parse_arg(str, &currentArgType)) {
                    print_help("failed to parse argument: %s", str);
                    return false;
                }

                if (currentArgType == CLI_ARG_UNKNOWN) {
                    BGL_LOG_W("unknown argument: %s", str);
                }

                argCount++;
                break;
            case PARSING_VAL:
                // output param not set or unknown argument
                if (!outArgs || currentArgType == CLI_ARG_UNKNOWN) {
                    continue;
                }

                // check if arg was already set
                for (int i = 0; i < argCount - 1; i++) {
                    if (outArgs[i].type == currentArgType) {
                        print_help("argument of type %d was already set", currentArgType);
                        return false;
                    }
                }

                if (!parse_value(currentArgType, str, outArgs + argCount - 1)) {
                    print_help("failed to parse value: %s", str);
                    return false;
                }

                break;
        }
    }

    if (outCount) {
        *outCount = argCount;
    }

    BGL_LOG_D("--------------------");
    return true;
}

static bool has_required_args(CliMode mode, const CliArgs* args) {
    static CliArgType GENERATE_REQ_ARGS[] = { CLI_ARG_ROWS, CLI_ARG_COLS, CLI_ARG_FREQ };
    static CliArgType VALIDATE_REQ_ARGS[] = { CLI_ARG_GRID, CLI_ARG_DICT, CLI_ARG_WORD };
    static CliArgType SOLVE_REQ_ARGS[] = { CLI_ARG_GRID, CLI_ARG_DICT, CLI_ARG_POLICY };
    static CliArgType PLAY_REQ_ARGS[] = { CLI_ARG_ROWS, CLI_ARG_COLS, CLI_ARG_FREQ, CLI_ARG_DICT, CLI_ARG_POLICY };

    CliArgType* requiredArgs = NULL;
    int requiredArgsCount = 0;
    switch (mode) {
        case CLI_MODE_GENERATE:
            requiredArgs = GENERATE_REQ_ARGS;
            requiredArgsCount = sizeof(GENERATE_REQ_ARGS) / sizeof(CliArgType);
            break;
        case CLI_MODE_VALIDATE:
            requiredArgs = VALIDATE_REQ_ARGS;
            requiredArgsCount = sizeof(VALIDATE_REQ_ARGS) / sizeof(CliArgType);
            break;
        case CLI_MODE_SOLVE:
            requiredArgs = SOLVE_REQ_ARGS;
            requiredArgsCount = sizeof(SOLVE_REQ_ARGS) / sizeof(CliArgType);
            break;
        case CLI_MODE_PLAY:
            requiredArgs = PLAY_REQ_ARGS;
            requiredArgsCount = sizeof(PLAY_REQ_ARGS) / sizeof(CliArgType);
            break;
        case CLI_MODE_UNKNOWN:
            return false;
    }

    for (int i = 0; i < requiredArgsCount; i++) {
        bool found = false;
        for (int j = 0; j < args->argCount; j++) {
            if (args->args[j].type == requiredArgs[i]) {
                found = true;
                break;
            }
        }

        if (!found) {
            return false;
        }
    }

    // found all
    return true;
}

static bool parse_arg(const char* str, CliArgType* out) {
    const size_t MIN_LEN = 3; // --x

    size_t len = strlen(str);
    if (len < MIN_LEN || strncmp(str, "--", 2)) {
        return false;
    }

    // --arg -> arg
    str += 2;

    if (!strcmp(str, "rows")) {
        *out = CLI_ARG_ROWS;
    }
    else if (!strcmp(str, "cols")) {
        *out = CLI_ARG_COLS;
    }
    else if (!strcmp(str, "freq")) {
        *out = CLI_ARG_FREQ;
    }
    else if (!strcmp(str, "grid")) {
        *out = CLI_ARG_GRID;
    }
    else if (!strcmp(str, "dict")) {
        *out = CLI_ARG_DICT;
    }
    else if (!strcmp(str, "word")) {
        *out = CLI_ARG_WORD;
    }
    else if (!strcmp(str, "policy")) {
        *out = CLI_ARG_POLICY;
    }
    else {
        *out = CLI_ARG_UNKNOWN;
    }

    return true;
}

static bool parse_value(CliArgType type, const char* str, CliArg* out) {
    switch (type) {
        case CLI_ARG_ROWS:
        case CLI_ARG_COLS:
        {
            char* end;
            int val = strtol(str, &end, 10);
            if (end == str) {
                return false;
            }

            out->rows = (CliRowsData){ val };
            break;
        }
        case CLI_ARG_FREQ:
        case CLI_ARG_GRID:
        case CLI_ARG_DICT:
        {
            // check if file exists before setting path
            if (!bgl_file_exists(str)) {
                return false;
            }

            out->freq = (CliFreqData){ str };
            break;
        }
        case CLI_ARG_WORD:
        {
            // just copy the word
            out->word = (CliWordData){ str };
            break;
        }
        case CLI_ARG_POLICY:
        {
            BglScorePolicyKind policy;
            if (!strcmp(str, "standard")) {
                policy = BGL_SCORE_STANDARD;
            }
            else if (!strcmp(str, "weighted")) {
                policy = BGL_SCORE_WEIGHTED;
            }
            else {
                // unknown policy
                return false;
            }

            out->policy = (CliPolicyData){ policy };
            break;
        }
        case CLI_ARG_UNKNOWN:
            break;
    }

    out->type = type;
    return true;
}
