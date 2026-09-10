#include "common.h"

#include <string.h>
#include <stdio.h>

#include <boggle/file_parser.h>
#include <boggle/grid_parser.h>
#include <boggle/log.h>

static void on_letter_parsed(const char* token, size_t tokenLen, double weight, void* userData);


BglGrid* cli_build_random_grid(int rows, int cols, const char* freqPath) {
    BglGrid* grid = bgl_grid_create(rows, cols);
    if (!grid) {
        BGL_LOG_E("failed to create %dx%d grid", rows, cols);
        return NULL;
    }

    BglVector frequencies = bgl_vec_create(sizeof(BglLetterFrequency), 64);
    if (!bgl_vec_valid(&frequencies)) {
        bgl_grid_destroy(grid);
        return NULL;
    }

    bool ok = bgl_file_parser_parse_file(freqPath, on_letter_parsed, &frequencies);
    if (!ok) {
        BGL_LOG_E("failed to parse file %s (expected format: LETTER WEIGHT per line)", freqPath);
    }
    else {
        ok = bgl_grid_generate_random(grid, frequencies.items, frequencies.size);
        if (!ok) {
            BGL_LOG_E("failed to generate random grid with the parsed frequencies");
        }
    }

    bgl_vec_destroy(&frequencies);

    if (!ok) {
        bgl_grid_destroy(grid);
        return NULL;
    }

    return grid;
}

BglGrid* cli_load_grid(const char* gridPath) {
    BglGrid* grid = bgl_grid_parser_parse(gridPath);
    if (!grid) {
        BGL_LOG_E("failed to parse grid: %s", gridPath);
    }
    return grid;
}

BglDictionary* cli_load_dict(const char* dictPath) {
    BglDictionary* dict = bgl_dict_load(dictPath);
    if (!dict) {
        BGL_LOG_E("failed to parse dict: %s", dictPath);
    }
    return dict;
}

void cli_print_path(const BglPath* path) {
    for (const BglPos* it = path->positions; it < path->positions + path->length; it++) {
        if (it == path->positions) {
            printf("(%d, %d) ", it->row, it->col);
        }
        else {
            printf("-> (%d, %d) ", it->row, it->col);
        }
    }
}

bool cli_word_seen(const BglVector* words, const char* word, size_t len) {
    for (size_t i = 0; i < words->size; i++) {
        const char* w = (const char*)bgl_vec_at(words, i);
        if (strlen(w) == len && strncmp(w, word, len) == 0) {
            return true;
        }
    }
    return false;
}

void cli_remember_word(BglVector* words, const char* word, size_t len) {
    CliWordBuf buf;
    memset(buf, 0, sizeof(buf));
    memcpy(buf, word, len);
    bgl_vec_push_back(words, buf);
}

static void on_letter_parsed(const char* token, size_t tokenLen, double weight, void* userData) {
    BglVector* pFrequencies = (BglVector*)userData;

    if (tokenLen != 1) {
        BGL_LOG_E("expected only 1 letter, but got %.*s", tokenLen, token);
        return;
    }

    BglLetterFrequency newItem = (BglLetterFrequency){ token[0], weight };
    bgl_vec_push_back(pFrequencies, &newItem);
}
