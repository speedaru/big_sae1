#include <boggle/grid_parser.h>
#include <boggle/tokenizer.h>
#include <boggle/io.h>
#include <boggle/log.h>
#include <boggle/alloc.h>

typedef struct {
    int rows;
    int cols;
} GridSize;

typedef struct {
    BglGrid* grid;
    size_t currentRow;
} GridCtx;

/**
 * @return false on failure, stop iterating
 */
typedef bool (*LineCallback)(const BglToken* line, void* userData);

static bool iterate_grid_file(const char* fileData, size_t fileSize, LineCallback callback, void* userData);

static bool on_line_get_grid_size(const BglToken* line, void* userData);

static bool on_line_extract_grid(const BglToken* line, void* userData);


BglGrid* bgl_grid_parser_parse(const char* gridFile) {
    char* fileData;
    size_t fileSize;
    if (!bgl_read_file(gridFile, &fileData, &fileSize)) {
        BGL_LOG_E("failed to read file %s", gridFile);
        return NULL;
    }
    
    GridSize gridSize = { 0, 0 };
    if (!iterate_grid_file(fileData, fileSize, on_line_get_grid_size, &gridSize)) {
        goto cleanup1;
    }

    // allocate grid
    BglGrid* grid = bgl_grid_create(gridSize.rows, gridSize.cols);
    if (!grid) {
        goto cleanup1;
    }

    // get grid data
    GridCtx ctx = (GridCtx){ grid, 0 };
    if (!iterate_grid_file(fileData, fileSize, on_line_extract_grid, &ctx)) {
        goto cleanup2;
    }

    BGL_FREE(fileData);
    return grid;

cleanup2:
    bgl_grid_destroy(grid);
cleanup1:
    BGL_FREE(fileData);
    return false;
}

static bool iterate_grid_file(const char* fileData, size_t fileSize, LineCallback callback, void* userData) {
    bool res = true;
    BglTokenizer* fileTokenizer = bgl_tokenizer_create(fileData, fileSize, "\n");
    BglToken line;

    // iterate over lines
    while (bgl_tokenizer_next(fileTokenizer, &line)) {
        size_t lineLen = line.end - line.start;

        // trim trailing \r left over from CRLF line endings
        if (lineLen > 0 && line.start[lineLen - 1] == '\r') {
            lineLen--;
            line.end -= 1;
        }

        // skip empty lines and lines starting with #
        if (lineLen == 0 || line.start[0] == '#') {
            continue;
        }

        if (!callback(&line, userData)) {
            res = false;
            goto cleanup;
        }
    }

cleanup:
    // destroy tokenizer
    bgl_tokenizer_destroy(fileTokenizer);
    return res;
}

static bool on_line_get_grid_size(const BglToken* line, void* userData) {
    GridSize* gridSize = userData;
    int lineLen = line->end - line->start;

    // first time
    if (gridSize->cols == 0) {
        gridSize->cols = lineLen;
    }

    // ensure consistent column sizes
    if (gridSize->cols != lineLen) {
        BGL_LOG_E("inconsistent column sizes");
        return false;
    }

    gridSize->rows += 1;
    return true;
}

static bool on_line_extract_grid(const BglToken* line, void* userData) {
    GridCtx* ctx = userData;
    int lineLen = line->end - line->start;

    if (ctx->grid->cols != lineLen) {
        BGL_LOG_E("grid columns and line mismatch");
        return false;
    }

    for (int i = 0; i < lineLen; i++) {
        // one char per cell in this file format
        char cell[2] = { line->start[i], '\0' };
        if (!bgl_grid_set(ctx->grid, (int)ctx->currentRow, i, cell)) {
            BGL_LOG_E("invalid cell '%c' at row %zu, column %d", cell[0], ctx->currentRow, i);
            return false;
        }
    }

    ctx->currentRow++;
    return true;
}
