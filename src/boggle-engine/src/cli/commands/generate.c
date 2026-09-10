#include "../commands.h"
#include "common.h"

int cli_cmd_generate(const CliArgs* args) {
    CliRowsData rowData = cli_get_arg(args, CLI_ARG_ROWS)->rows;
    CliColsData colData = cli_get_arg(args, CLI_ARG_COLS)->cols;
    CliFreqData freqData = cli_get_arg(args, CLI_ARG_FREQ)->freq;

    BglGrid* grid = cli_build_random_grid(rowData.count, colData.count, freqData.path);
    if (!grid) {
        return 1;
    }

    bgl_grid_print(grid);
    bgl_grid_destroy(grid);
    return 0;
}
