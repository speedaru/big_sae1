#include "../commands.h"
#include <stdio.h>

#include <boggle/log.h>
#include <boggle/grid_parser.h>
#include <boggle/solver.h>
#include <boggle/score.h>

int cli_cmd_solve(const CliArgs* args) {
    int res = 1;
    CliGridData gridData = cli_get_arg(args, CLI_ARG_GRID)->grid;
    CliDictData dictData = cli_get_arg(args, CLI_ARG_DICT)->dict;
    CliPolicyData policyData = cli_get_arg(args, CLI_ARG_POLICY)->policy;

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

    // get policy
    const BglScorePolicy* policy = bgl_score_policy(policyData.policy);

    // solve
    BglVector words = bgl_solve(grid, dict);
    if (!bgl_vec_valid(&words)) {
        goto cleanup2;
    }

    printf("found words:\n");
    int totalScore = 0;
    for (const BglFoundWord* it = bgl_vec_begin(&words); it < (const BglFoundWord*)bgl_vec_end(&words); it++) {
        const BglPath* path = &it->path;
        int score = bgl_score_word(policy, it);
        totalScore += score;

        printf("%.*s (%d points): ", (int)path->length, it->word, score);

        // print path
        for (size_t i = 0; i < path->length; i++) {
            const BglPos* pos = path->positions + i;
            if (pos == path->positions) {
                printf("(%d, %d) ", pos->row, pos->col);
            }
            else {
                printf("-> (%d, %d) ", pos->row, pos->col);
            }
        }

        printf("\n");
    }
    printf("total score: %d points\n", totalScore);

    res = 0;

    bgl_vec_destroy(&words);
cleanup2:
    bgl_dict_destroy(dict);
cleanup1:
    bgl_grid_destroy(grid);
ret:
    return res;
}
