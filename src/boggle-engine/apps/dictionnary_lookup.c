#include <boggle/app.h>
#include <boggle/dictionary.h>

int main(int argc, const char** argv) {
    if (!bgl_app_begin(argc, argv)) {
        return BGL_EXIT_AUTHOR;
    }

    if (argc != 3) {
        return bgl_app_end(BGL_EXIT_BAD_ARGS);
    }

    BglDictionary* dict = bgl_dict_open(argv[1], BGL_DICT_ON_DISK);
    if (!dict) {
        return bgl_app_end(BGL_EXIT_FILE_ERROR);
    }

    BglExit res = BGL_EXIT_FILE_ERROR;
    switch (bgl_dict_lookup_cstr(dict, argv[2], NULL)) {
        case BGL_LOOKUP_WORD:
            res = BGL_EXIT_OK;
            break;
        case BGL_LOOKUP_PREFIX:
            res = BGL_EXIT_WORD_IS_PREFIX;
            break;
        case BGL_LOOKUP_ABSENT:
            res = BGL_EXIT_WORD_NOT_IN_DICT;
            break;
        case BGL_LOOKUP_ERROR:
            res = BGL_EXIT_FILE_ERROR;
            break;
    }

    bgl_dict_close(dict);
    return bgl_app_end(res);
}
