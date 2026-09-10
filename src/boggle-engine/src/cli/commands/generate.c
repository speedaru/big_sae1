#include "../commands.h"
#include <boggle/log.h>
#include <boggle/grid.h>
#include <boggle/file_parser.h>
#include <boggle/vector.h>

static void on_word_parsed(const char* token, size_t tokenLen, double weight, void* userData);


int cli_cmd_generate(const CliArgs* args) {
    int res = 1;
    CliRowsData rowData = cli_get_arg(args, CLI_ARG_ROWS)->rows;
    CliColsData colData = cli_get_arg(args, CLI_ARG_COLS)->cols;
    CliFreqData freqData = cli_get_arg(args, CLI_ARG_FREQ)->freq;

    BglGrid* grid = bgl_grid_create(rowData.count, colData.count);
    if (!grid) {
        goto ret;
    }

    BglVector frequencies = bgl_vec_create(sizeof(BglLetterFrequency), 64);
    if (!bgl_vec_valid(&frequencies)) {
        goto cleanup1;
    }

    if (!bgl_file_parser_parse_file(freqData.path, on_word_parsed, &frequencies)) {
        BGL_LOG_E("failed to parse file %s (expected format: LETTER WEIGHT per line)", freqData.path);
        goto cleanup2;
    }

    // generate random grid
    if (!bgl_grid_generate_random(grid, frequencies.items, frequencies.size)) {
        BGL_LOG_E("failed to generate random grid with the parsed frequencies");
        goto cleanup2;
    }

    // print grid
    bgl_grid_print(grid);
    res = 0; // success

cleanup2:
    bgl_vec_destroy(&frequencies);
cleanup1:
    bgl_grid_destroy(grid);
ret:
    return res;
}

static void on_word_parsed(const char* token, size_t tokenLen, double weight, void* userData) {
    // insert frequency into frequency list
    BglVector* pFrequencies = (BglVector*)userData;

    if (tokenLen != 1) {
        BGL_LOG_E("expected only 1 letter, but got %.*s", tokenLen, token);
        return;
    }

    BglLetterFrequency newItem = (BglLetterFrequency){ token[0], weight };
    bgl_vec_push_back(pFrequencies, &newItem);
}
