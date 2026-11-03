#include <boggle/author.h>
#include <boggle/score.h>
#include <stdio.h>

#include <boggle/exit_codes.h>
#include <boggle/log.h>

int main(int argc, const char** argv) {
    bgl_log_init(NULL, BGL_LOG_ERROR);

    if (bgl_author_requested(argc, argv)) {
        bgl_author_print();
        bgl_log_shutdown();
        return BGL_EXIT_AUTHOR;
    }

    printf("%d\n", bgl_score_cstrs(argv + 1, argc - 1));

    bgl_log_shutdown();
    return BGL_EXIT_OK;
}
