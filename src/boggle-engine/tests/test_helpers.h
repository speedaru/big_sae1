#ifndef BGL_TEST_HELPERS_H
#define BGL_TEST_HELPERS_H

#include <stdio.h>

#include <boggle/dictionary.h>

// builds the .txt fixture into a .lex in the working directory (one per fixture) and opens it
static inline BglDictionary* open_fixture_mode(const char* name, BglDictMode mode) {
    char txtPath[512];
    char lexPath[256];
    snprintf(txtPath, sizeof(txtPath), "%s/%s", BGL_TEST_FIXTURES_DIR, name);
    snprintf(lexPath, sizeof(lexPath), "%s.lex", name);

    if (!bgl_dict_build(txtPath, lexPath)) {
        return NULL;
    }

    return bgl_dict_open(lexPath, mode);
}

// the apps read the dictionary from disk, so the tests do too by default
static inline BglDictionary* open_fixture(const char* name) {
    return open_fixture_mode(name, BGL_DICT_ON_DISK);
}

#endif /* BGL_TEST_HELPERS_H */
