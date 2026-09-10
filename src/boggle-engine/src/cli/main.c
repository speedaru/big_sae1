#include <boggle/boggle.h>
#include "args.h"
#include "commands.h"

int main(int argc, const char** argv) {
    CliArgs* args;
    if (!cli_parse_args(argc, argv, &args)) {
        return 1;
    }

    BGL_LOG_D("cli mode: %d", args->mode);
    BGL_LOG_D("arg count: %d", args->argCount);

    int res = 0;
    switch (args->mode) {
        case CLI_MODE_GENERATE:
            res = cli_cmd_generate(args);
            break;
        case CLI_MODE_VALIDATE:
            res = cli_cmd_validate(args);
            break;
        case CLI_MODE_SOLVE:
            res = cli_cmd_solve(args);
            break;
        case CLI_MODE_PLAY:
            res = cli_cmd_play(args);
            break;
        case CLI_MODE_UNKNOWN:
            break;
    }

    BGL_FREE(args);
    return res;
}

