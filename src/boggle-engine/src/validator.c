#include <boggle/validator.h>
#include <string.h>

#include <boggle/log.h>

/**
 * @brief true if pos already appears among the first path->length entries of path
 */
static bool path_contains_pos(const BglPath* path, BglPos pos);

/**
 * @brief recursive DFS with backtracking
 * @return on success, path contains the full path to the word, on failure its unchanged
 */
static bool grid_dfs(const BglGrid* grid, BglPos pos, const char* word, size_t wordLen, BglPath* path);


bool bgl_validate_word(const BglGrid* grid, const BglDictionary* dict, const char* word, BglPath* out_path) {
    if (!grid || !dict || !word) {
        BGL_LOG_E("can't validate word because grid or dict or word were null");
        return false;
    }

    if (!bgl_dict_contains_cstr(dict, word)) {
        // word doesn't exist in dictionary
        return false;
    }

    size_t wordLen = strlen(word);
    if (wordLen == 0 || wordLen > BGL_PATH_MAX_LENGTH) {
        BGL_LOG_W("word \"%s\" has length %zu, which can't fit in a path (max %d)", word, wordLen, BGL_PATH_MAX_LENGTH);
        return false;
    }

    // try every cell as a starting point for the first letter
    for (int row = 0; row < grid->rows; row++) {
        for (int col = 0; col < grid->cols; col++) {
            BglPath path;
            memset(&path, 0, sizeof(path));

            BglPos pos = { row, col };
            if (grid_dfs(grid, pos, word, wordLen, &path)) {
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

static bool grid_dfs(const BglGrid* grid, BglPos pos, const char* word, size_t wordLen, BglPath* path) {
    if (bgl_grid_at(grid, pos.row, pos.col) != word[path->length]) {
        // wrong letter for this step
        return false;
    }

    if (path_contains_pos(path, pos)) {
        // cell already used earlier in this path
        return false;
    }

    // extend the path with this cell
    path->positions[path->length] = pos;
    path->length++;

    if (path->length == wordLen) {
        // matched every letter
        return true;
    }

    BglPos neighbors[BGL_GRID_NEIGHBOR_COUNT];
    int neighborCount = bgl_grid_neighbors(grid, pos, neighbors);
    for (int i = 0; i < neighborCount; i++) {
        if (grid_dfs(grid, neighbors[i], word, wordLen, path)) {
            return true;
        }
    }

    // dead end, go back and try with next neighbor
    path->length--;
    return false;
}
