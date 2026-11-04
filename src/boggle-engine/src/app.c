#include <boggle/app.h>
#include <stddef.h>

#include <boggle/author.h>
#include <boggle/log.h>

bool bgl_app_begin(int argc, const char** argv) {
    bgl_log_init(NULL, BGL_LOG_ERROR);

    if (bgl_author_requested(argc, argv)) {
        bgl_author_print();
        bgl_log_shutdown();
        return false;
    }

    return true;
}

int bgl_app_end(BglExit code) {
    bgl_log_shutdown();
    return code;
}
