#include <boggle/validator.h>
#include <ctype.h>
#include <string.h>

#include <boggle/log.h>

// true if pos already appears among the first path->length entries of path
static bool path_contains_pos(const BglPath* path, BglPos pos);

// true if the letters of cell are exactly word[offset...]
static bool cell_matches(const BglLetter* cell, const char* word, size_t wordLen, size_t offset);

/**
 * @brief recursive DFS with backtracking, offset is how many letters of word are already matched
 * @return on success, path contains the full path to the word, on failure its unchanged
 */
static bool grid_dfs(const BglGrid* grid, BglPos pos, const char* word, size_t wordLen, size_t offset, BglPath* path);


bool bgl_validate_word(const BglGrid* grid, const BglDictionary* dict, const char* word, BglPath* out_path) {
    if (!grid || !dict || !word) {
        BGL_LOG_E("can't validate word because grid or dict or word were null");
        return false;
    }

    const BglLookup found = bgl_dict_lookup_cstr(dict, word, NULL);
    if (found == BGL_LOOKUP_ERROR) {
        BGL_LOG_E("failed to read the dictionary");
        return false;
    }
    if (found != BGL_LOOKUP_WORD) {
        // word doesn't exist in dictionary
        return false;
    }

    return bgl_grid_find_word(grid, word, out_path);
}

bool bgl_grid_find_word(const BglGrid* grid, const char* word, BglPath* out_path) {
    if (!grid || !word) {
        BGL_LOG_E("can't find word because grid or word were null");
        return false;
    }

    size_t wordLen = strlen(word);
    if (wordLen == 0 || wordLen > BGL_WORD_MAX_LEN) {
        BGL_LOG_W("word '%s' has length %zu, which can't fit in a path (max %d)", word, wordLen, BGL_WORD_MAX_LEN);
        return false;
    }

    // try every cell as a starting point for the first letter
    for (int row = 0; row < grid->rows; row++) {
        for (int col = 0; col < grid->cols; col++) {
            BglPath path;
            memset(&path, 0, sizeof(path));

            BglPos pos = { row, col };
            if (grid_dfs(grid, pos, word, wordLen, 0, &path)) {
                if (out_path) {
                    *out_path = path;
                }
                return true;
            }
        }
    }

    return false;
}

static bool path_contains_pos(const BglPath* path, BglPos pos) {
    for (size_t i = 0; i < path->length; i++) {
        if (path->positions[i].row == pos.row && path->positions[i].col == pos.col) {
            return true;
        }
    }
    return false;
}

static bool cell_matches(const BglLetter* cell, const char* word, size_t wordLen, size_t offset) {
    size_t cellLen = strlen(cell->letters);
    if (offset + cellLen > wordLen) {
        return false;
    }

    for (size_t i = 0; i < cellLen; i++) {
        if (cell->letters[i] != toupper((unsigned char)word[offset + i])) {
            return false;
        }
    }
    return true;
}

static bool grid_dfs(const BglGrid* grid, BglPos pos, const char* word, size_t wordLen, size_t offset, BglPath* path) {
    const BglLetter* cell = bgl_grid_at(grid, pos.row, pos.col);
    if (!cell || !cell_matches(cell, word, wordLen, offset)) {
        // wrong letters for this step
        return false;
    }

    if (path_contains_pos(path, pos) || path->length == BGL_PATH_MAX_LENGTH) {
        // cell already used earlier in this path, or path is full
        return false;
    }

    // extend the path with this cell
    path->positions[path->length] = pos;
    path->length++;
    offset += strlen(cell->letters);

    if (offset == wordLen) {
        // matched every letter
        return true;
    }

    BglPos neighbors[BGL_GRID_NEIGHBOR_COUNT];
    int neighborCount = bgl_grid_neighbors(grid, pos, neighbors);
    for (int i = 0; i < neighborCount; i++) {
        if (grid_dfs(grid, neighbors[i], word, wordLen, offset, path)) {
            return true;
        }
    }

    // dead end, go back and try with next neighbor
    path->length--;
    return false;
}
