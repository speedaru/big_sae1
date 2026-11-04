#include <boggle/app.h>
#include <boggle/frequency.h>
#include <boggle/grid.h>
#include <boggle/parse.h>
#include <boggle/vector.h>

int main(int argc, const char** argv) {
    if (!bgl_app_begin(argc, argv)) {
        return BGL_EXIT_AUTHOR;
    }

    int rows;
    int cols;
    if (argc != 4 || !bgl_parse_uint(argv[2], &rows) || !bgl_parse_uint(argv[3], &cols)) {
        return bgl_app_end(BGL_EXIT_BAD_ARGS);
    }

    BglVector frequencies = bgl_freq_file_parse(argv[1]);
    if (!bgl_vec_valid(&frequencies)) {
        return bgl_app_end(BGL_EXIT_FILE_ERROR);
    }

    BglExit res = BGL_EXIT_OK;
    BglGrid* grid = bgl_grid_create(rows, cols);
    if (!grid) {
        res = BGL_EXIT_BAD_ARGS;
    } else if (!bgl_grid_generate_random(grid, bgl_vec_begin(&frequencies), frequencies.size)) {
        res = BGL_EXIT_FILE_ERROR;
    } else {
        bgl_grid_print_line(grid);
    }

    if (grid) {
        bgl_grid_destroy(grid);
    }
    bgl_vec_destroy(&frequencies);
    return bgl_app_end(res);
}
