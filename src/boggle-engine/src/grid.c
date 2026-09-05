#include <boggle/grid.h>
#include <memory.h>

#include <boggle/log.h>
#include <boggle/alloc.h>

BglGrid* bgl_grid_create(int rows, int cols) {
    size_t gridSize = sizeof(char) * rows * cols;

    BglGrid* grid = BGL_MALLOC(sizeof(BglGrid) + gridSize);
    if (!grid) {
        BGL_LOG_E("failed to allocate grid of dimensions %d x %d", rows, cols);
        return NULL;
    }

    // zero out letters
    memset(&grid->cells, 0, gridSize);

    BGL_LOG_T("initialized grid of size %d x %d", rows, cols);
    return grid;
}

BglGrid* bgl_grid_generate_random(const BglLetterFrequency* frequencies, size_t frequency_count) {

}
