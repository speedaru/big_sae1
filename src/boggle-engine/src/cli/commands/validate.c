#include "../commands.h"
#include <stdio.h>

#include <boggle/log.h>
#include <boggle/grid_parser.h>
#include <boggle/dictionary.h>
#include <boggle/validator.h>

int cli_cmd_validate(const CliArgs* args) {
    int res = 1;
    CliGridData gridData = cli_get_arg(args, CLI_ARG_GRID)->grid;
    CliDictData dictData = cli_get_arg(args, CLI_ARG_DICT)->dict;
    CliWordData wordData = cli_get_arg(args, CLI_ARG_WORD)->word;

    // load grid
    BglGrid* grid = bgl_grid_parser_parse(gridData.path);
    if (!grid) {
        BGL_LOG_E("failed to parse grid: %s", gridData.path);
        goto ret;
    }

    bgl_grid_print(grid);

    // load dict
    BglDictionary* dict = bgl_dict_load(dictData.path);
    if (!dict) {
        BGL_LOG_E("failed to parse dict: %s", dictData.path);
        goto cleanup1;
    }
    
    if (!bgl_dict_contains_cstr(dict, wordData.word)) {
        printf("%s is not in the dictionary\n", wordData.word);
        res = 0;
        goto cleanup2;
    }

    BglPath path;
    if (bgl_validate_word(grid, dict, wordData.word, &path)) {
        printf("%s is in the grid:\n", wordData.word);
        for (const BglPos* it = path.positions; it < path.positions + path.length; it++) {
            if (it == path.positions) {
                printf("(%d, %d) ", it->row, it->col);
            }
            else {
                printf("-> (%d, %d) ", it->row, it->col);
            }
        }
        printf("\n");
    }
    else {
        printf("%s is not in the grid\n", wordData.word);
    }

    res = 0;

cleanup2:
    bgl_dict_destroy(dict);
cleanup1:
    bgl_grid_destroy(grid);
ret:
    return res;
}
