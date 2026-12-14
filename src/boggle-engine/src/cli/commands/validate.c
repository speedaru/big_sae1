#include "../commands.h"
#include "common.h"
#include <stdio.h>

#include <boggle/validator.h>

int cli_cmd_validate(const CliArgs* args) {
    int res = 1;
    CliGridData gridData = cli_get_arg(args, CLI_ARG_GRID)->grid;
    CliDictData dictData = cli_get_arg(args, CLI_ARG_DICT)->dict;
    CliWordData wordData = cli_get_arg(args, CLI_ARG_WORD)->word;

    BglGrid* grid = cli_load_grid(gridData.path);
    if (!grid) {
        goto ret;
    }

    bgl_grid_print(grid);

    BglDictionary* dict = cli_load_dict(dictData.path);
    if (!dict) {
        goto cleanup1;
    }

    if (bgl_dict_lookup_cstr(dict, wordData.word, NULL) != BGL_LOOKUP_WORD) {
        printf("%s is not in the dictionary\n", wordData.word);
        res = 0;
        goto cleanup2;
    }

    BglPath path;
    if (bgl_validate_word(grid, dict, wordData.word, &path)) {
        printf("%s is in the grid:\n", wordData.word);
        cli_print_path(&path);
        printf("\n");
    }
    else {
        printf("%s is not in the grid\n", wordData.word);
    }

    res = 0;

cleanup2:
    bgl_dict_close(dict);
cleanup1:
    bgl_grid_destroy(grid);
ret:
    return res;
}
