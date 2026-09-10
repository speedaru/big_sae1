#include "../commands.h"
#include "common.h"
#include <stdio.h>

#include <boggle/solver.h>
#include <boggle/score.h>

int cli_cmd_solve(const CliArgs* args) {
    int res = 1;
    CliGridData gridData = cli_get_arg(args, CLI_ARG_GRID)->grid;
    CliDictData dictData = cli_get_arg(args, CLI_ARG_DICT)->dict;
    CliPolicyData policyData = cli_get_arg(args, CLI_ARG_POLICY)->policy;

    BglGrid* grid = cli_load_grid(gridData.path);
    if (!grid) {
        goto ret;
    }

    bgl_grid_print(grid);

    BglDictionary* dict = cli_load_dict(dictData.path);
    if (!dict) {
        goto cleanup1;
    }

    const BglScorePolicy* policy = bgl_score_policy(policyData.policy);

    BglVector words = bgl_solve(grid, dict);
    if (!bgl_vec_valid(&words)) {
        goto cleanup2;
    }

    printf("found words:\n");
    int totalScore = 0;
    for (const BglFoundWord* it = bgl_vec_begin(&words); it < (const BglFoundWord*)bgl_vec_end(&words); it++) {
        int score = bgl_score_word(policy, it);
        totalScore += score;

        printf("%.*s (%d points): ", (int)it->path.length, it->word, score);
        cli_print_path(&it->path);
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
