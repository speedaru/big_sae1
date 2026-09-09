#ifndef BGL_CLI_COMMANDS_H
#define BGL_CLI_COMMANDS_H

#include "args.h"

int cli_cmd_generate(const CliArgs* args);
int cli_cmd_validate(const CliArgs* args);
int cli_cmd_solve(const CliArgs* args);
int cli_cmd_play(const CliArgs* args);

#endif /* BGL_CLI_COMMANDS_H */
