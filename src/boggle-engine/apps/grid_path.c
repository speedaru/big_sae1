#include <stdio.h>

#include <boggle/app.h>
#include <boggle/grid.h>
#include <boggle/parse.h>
#include <boggle/validator.h>

int main(int argc, const char** argv) {
    if (!bgl_app_begin(argc, argv)) {
        return BGL_EXIT_AUTHOR;
    }

    int rows;
    int cols;
    if (argc < 4 || !bgl_parse_uint(argv[2], &rows) || !bgl_parse_uint(argv[3], &cols)) {
        return bgl_app_end(BGL_EXIT_BAD_ARGS);
    }

    BglGrid* grid = bgl_grid_from_cells(rows, cols, argv + 4, (size_t)(argc - 4));
    if (!grid) {
        return bgl_app_end(BGL_EXIT_BAD_ARGS);
    }

    BglExit res = BGL_EXIT_WORD_NOT_IN_GRID;
    BglPath path;
    if (bgl_grid_find_word(grid, argv[1], &path)) {
        for (size_t i = 0; i < path.length; i++) {
            printf(i == 0 ? "%d" : " %d", path.positions[i].row * cols + path.positions[i].col);
        }
        printf("\n");
        res = BGL_EXIT_OK;
    }

    bgl_grid_destroy(grid);
    return bgl_app_end(res);
}
