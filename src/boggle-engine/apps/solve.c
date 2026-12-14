#include <stdio.h>

#include <boggle/app.h>
#include <boggle/dictionary.h>
#include <boggle/grid.h>
#include <boggle/parse.h>
#include <boggle/solver.h>

// userData is a bool, true until the first word is printed
static bool print_word(const BglFoundWord* word, void* userData) {
    bool* first = userData;
    printf(*first ? "%s" : " %s", word->word);
    *first = false;
    return true;
}

int main(int argc, const char** argv) {
    if (!bgl_app_begin(argc, argv)) {
        return BGL_EXIT_AUTHOR;
    }

    int minLength;
    int rows;
    int cols;
    if (argc < 5 || !bgl_parse_uint(argv[2], &minLength) || !bgl_parse_uint(argv[3], &rows) || !bgl_parse_uint(argv[4], &cols)) {
        return bgl_app_end(BGL_EXIT_BAD_ARGS);
    }

    BglGrid* grid = bgl_grid_from_cells(rows, cols, argv + 5, (size_t)(argc - 5));
    if (!grid) {
        return bgl_app_end(BGL_EXIT_BAD_ARGS);
    }

    BglDictionary* dict = bgl_dict_open(argv[1], BGL_DICT_ON_DISK);
    if (!dict) {
        bgl_grid_destroy(grid);
        return bgl_app_end(BGL_EXIT_FILE_ERROR);
    }

    bool first = true;
    BglExit res = BGL_EXIT_OK;
    if (bgl_solve_for_each(grid, dict, (size_t)minLength, print_word, &first)) {
        printf("\n");
    }
    else {
        res = BGL_EXIT_FILE_ERROR;
    }

    bgl_dict_close(dict);
    bgl_grid_destroy(grid);
    return bgl_app_end(res);
}
