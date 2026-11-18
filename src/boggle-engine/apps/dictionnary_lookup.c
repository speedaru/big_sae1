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

    BglExit res = BGL_EXIT_WORD_NOT_IN_DICT;
    if (bgl_dict_contains_cstr(dict, argv[2])) {
        res = BGL_EXIT_OK;
    }
    else if (argv[2][0] != '\0' && bgl_dict_has_prefix_cstr(dict, argv[2])) {
        res = BGL_EXIT_WORD_IS_PREFIX;
    }

    bgl_dict_destroy(dict);
    return bgl_app_end(res);
}
