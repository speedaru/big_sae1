#include <boggle/app.h>
#include <boggle/dictionary.h>

int main(int argc, const char** argv) {
    if (!bgl_app_begin(argc, argv)) {
        return BGL_EXIT_AUTHOR;
    }

    if (argc != 3) {
        return bgl_app_end(BGL_EXIT_BAD_ARGS);
    }

    BglDictionary* dict = bgl_dict_load(argv[1]);
    if (!dict) {
        return bgl_app_end(BGL_EXIT_FILE_ERROR);
    }

    BglExit res = bgl_dict_save(dict, argv[2]) ? BGL_EXIT_OK : BGL_EXIT_FILE_ERROR;

    bgl_dict_destroy(dict);
    return bgl_app_end(res);
}
