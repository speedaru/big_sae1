#ifndef BGL_CLI_ARGS_H
#define BGL_CLI_ARGS_H

#include <stdbool.h>

#include <boggle/score.h>

// enums

typedef enum {
    CLI_MODE_GENERATE,
    CLI_MODE_VALIDATE,
    CLI_MODE_SOLVE,
    CLI_MODE_PLAY,
    CLI_MODE_UNKNOWN,
} CliMode;

typedef enum {
    CLI_ARG_ROWS,
    CLI_ARG_COLS,
    CLI_ARG_FREQ,
    CLI_ARG_GRID,
    CLI_ARG_DICT,
    CLI_ARG_WORD,
    CLI_ARG_POLICY,
    CLI_ARG_UNKNOWN,
} CliArgType;

// argument specific data

typedef struct {
    int count;
} CliRowsData, CliColsData;

typedef struct {
    const char* path;
} CliFreqData, CliGridData, CliDictData;

typedef struct {
    const char* word;
} CliWordData;

typedef struct {
    BglScorePolicyKind policy;
} CliPolicyData;

// argument structs

typedef struct {
    CliArgType type;
    union {
        CliRowsData rows;
        CliColsData cols;
        CliFreqData freq;
        CliGridData grid;
        CliDictData dict;
        CliWordData word;
        CliPolicyData policy;
    };
} CliArg;

typedef struct {
    CliMode mode;
    int argCount;
    CliArg args[];
} CliArgs;

bool cli_parse_args(int argc, const char** argv, CliArgs** out);

/**
 * @brief retrieve a specific argument type if its present
 */
const CliArg* cli_get_arg(const CliArgs* args, CliArgType type);

#endif /* BGL_CLI_ARGS_H */
