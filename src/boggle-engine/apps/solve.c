#include <stdio.h>

#include <boggle/app.h>
#include <boggle/dictionary.h>
#include <boggle/grid.h>
#include <boggle/parse.h>
#include <boggle/solver.h>
#include <boggle/vector.h>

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

    BglDictionary* dict = bgl_dict_load(argv[1]);
    if (!dict) {
        bgl_grid_destroy(grid);
        return bgl_app_end(BGL_EXIT_FILE_ERROR);
    }

    BglVector words = bgl_solve(grid, dict, (size_t)minLength);
    BglExit res = BGL_EXIT_OK;
    if (bgl_vec_valid(&words)) {
        for (const BglFoundWord* it = bgl_vec_begin(&words); it < (const BglFoundWord*)bgl_vec_end(&words); it++) {
            printf(it == bgl_vec_begin(&words) ? "%s" : " %s", it->word);
        }
        printf("\n");
        bgl_vec_destroy(&words);
    }
    else {
        res = BGL_EXIT_FILE_ERROR;
    }

    bgl_dict_destroy(dict);
    bgl_grid_destroy(grid);
    return bgl_app_end(res);
}
