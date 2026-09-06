#include <stdio.h>
#include <boggle/boggle.h>

int main() {
    BglLetterFrequency letters[] = {
        { 'a', 0.5 }, { 'b', 0.5 }, { 'c', 0.1 }, { 'i', 2.0 }
    };

    BglGrid* grid = bgl_grid_create(6, 6);
    if (!grid) {
        BGL_LOG_E("invalid grid");
        return 1;
    }

    if (bgl_grid_generate_random(grid, letters, sizeof(letters) / sizeof(BglLetterFrequency))) {
        bgl_grid_print(grid);
        BGL_LOG_D("printed letters");
    }
    else {
        BGL_LOG_E("failed to generate random grid");
    }

    bgl_grid_destroy(grid);
}
