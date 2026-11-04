#include <stdio.h>

#include <boggle/app.h>
#include <boggle/score.h>

int main(int argc, const char** argv) {
    if (!bgl_app_begin(argc, argv)) {
        return BGL_EXIT_AUTHOR;
    }

    printf("%d\n", bgl_score_cstrs(argv + 1, argc - 1));

    return bgl_app_end(BGL_EXIT_OK);
}
