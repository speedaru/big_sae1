#include <boggle/author.h>

#include <stdio.h>
#include <string.h>

static const char* const s_authors[] = {
    "Iegor TAFTAI",
};

#define BGL_AUTHOR_COUNT (sizeof(s_authors) / sizeof(s_authors[0]))


bool bgl_author_requested(int argc, const char** argv) {
    return argc == 2 && argv != NULL && argv[1] != NULL && strcmp(argv[1], "author") == 0;
}

void bgl_author_print(void) {
    printf("Auteur: ");
    for (size_t i = 0; i < BGL_AUTHOR_COUNT; i++) {
        if (i != 0) {
            printf(", ");
        }
        printf("%s", s_authors[i]);
    }
    printf("\n");
}
