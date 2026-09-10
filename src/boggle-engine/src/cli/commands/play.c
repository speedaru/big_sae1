#include "../commands.h"
#include "common.h"
#include <stdio.h>
#include <string.h>

#include <boggle/log.h>
#include <boggle/validator.h>
#include <boggle/solver.h>
#include <boggle/score.h>

/**
 * @brief reads words from stdin until a blank line or EOF, scoring each
 * valid, not yet guessed word and remembering it in guessed
 * @return the player's total score
 */
static int play_guess_loop(BglGrid* grid, BglDictionary* dict, const BglScorePolicy* policy, BglVector* guessed);

/**
 * @brief solves the grid, prints every findable word (marking which ones
 * the player already guessed) and the final score summary
 */
static void play_reveal(BglGrid* grid, BglDictionary* dict, const BglScorePolicy* policy, const BglVector* guessed, int playerScore);


int cli_cmd_play(const CliArgs* args) {
    int res = 1;
    CliRowsData rowData = cli_get_arg(args, CLI_ARG_ROWS)->rows;
    CliColsData colData = cli_get_arg(args, CLI_ARG_COLS)->cols;
    CliFreqData freqData = cli_get_arg(args, CLI_ARG_FREQ)->freq;
    CliDictData dictData = cli_get_arg(args, CLI_ARG_DICT)->dict;
    CliPolicyData policyData = cli_get_arg(args, CLI_ARG_POLICY)->policy;

    BglGrid* grid = cli_build_random_grid(rowData.count, colData.count, freqData.path);
    if (!grid) {
        goto ret;
    }

    printf("your grid:\n");
    bgl_grid_print(grid);

    BglDictionary* dict = cli_load_dict(dictData.path);
    if (!dict) {
        goto cleanupGrid;
    }

    const BglScorePolicy* policy = bgl_score_policy(policyData.policy);

    BglVector guessed = bgl_vec_create(sizeof(CliWordBuf), 16);
    if (!bgl_vec_valid(&guessed)) {
        goto cleanupDict;
    }

    printf("\nenter words you find, blank line to finish:\n");
    int playerScore = play_guess_loop(grid, dict, policy, &guessed);

    play_reveal(grid, dict, policy, &guessed, playerScore);

    res = 0;

    bgl_vec_destroy(&guessed);
cleanupDict:
    bgl_dict_destroy(dict);
cleanupGrid:
    bgl_grid_destroy(grid);
ret:
    return res;
}

static int play_guess_loop(BglGrid* grid, BglDictionary* dict, const BglScorePolicy* policy, BglVector* guessed) {
    int playerScore = 0;
    char buffer[64];

    while (true) {
        printf("> ");
        fflush(stdout);

        if (!fgets(buffer, sizeof(buffer), stdin)) {
            break;
        }

        size_t len = strcspn(buffer, "\r\n");
        buffer[len] = '\0';
        if (len == 0) {
            break;
        }

        if (!bgl_dict_contains_cstr(dict, buffer)) {
            printf("\"%s\" is not a word\n", buffer);
            continue;
        }

        BglPath path;
        if (!bgl_validate_word(grid, dict, buffer, &path)) {
            printf("\"%s\" is not on this grid\n", buffer);
            continue;
        }

        if (cli_word_seen(guessed, buffer, len)) {
            printf("you already found \"%s\"\n", buffer);
            continue;
        }

        BglFoundWord found;
        memset(&found, 0, sizeof(found));
        memcpy(found.word, buffer, len);
        found.path = path;
        found.weight = bgl_dict_word_weight_cstr(dict, buffer);

        int points = bgl_score_word(policy, &found);
        playerScore += points;
        printf("correct! +%d points\n", points);

        cli_remember_word(guessed, buffer, len);
    }

    return playerScore;
}

static void play_reveal(BglGrid* grid, BglDictionary* dict, const BglScorePolicy* policy, const BglVector* guessed, int playerScore) {
    BglVector allWords = bgl_solve(grid, dict);
    if (!bgl_vec_valid(&allWords)) {
        BGL_LOG_E("failed to solve grid");
        return;
    }

    // dedupe words before scoring, because a word can be spelled with multiple paths
    BglVector shown = bgl_vec_create(sizeof(CliWordBuf), 16);
    if (!bgl_vec_valid(&shown)) {
        bgl_vec_destroy(&allWords);
        return;
    }

    int maxScore = 0;
    int totalWords = 0;
    int wordsFound = 0;
    printf("\nall words on this grid:\n");
    for (const BglFoundWord* it = bgl_vec_begin(&allWords); it < (const BglFoundWord*)bgl_vec_end(&allWords); it++) {
        if (cli_word_seen(&shown, it->word, it->path.length)) {
            continue;
        }
        cli_remember_word(&shown, it->word, it->path.length);

        int points = bgl_score_word(policy, it);
        maxScore += points;
        totalWords++;

        bool found = cli_word_seen(guessed, it->word, it->path.length);
        if (found) {
            wordsFound++;
        }

        printf("  [%c] %.*s (%d points)\n", found ? 'x' : ' ', (int)it->path.length, it->word, points);
    }

    printf("\nyou scored %d / %d points (%d/%d words found)\n", playerScore, maxScore, wordsFound, totalWords);

    bgl_vec_destroy(&shown);
    bgl_vec_destroy(&allWords);
}
