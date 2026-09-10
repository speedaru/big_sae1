#include <boggle/file_parser.h>
#include <assert.h>
#include <memory.h>
#include <stdlib.h>

#include <boggle/alloc.h>
#include <boggle/log.h>
#include <boggle/io.h>
#include <boggle/tokenizer.h>

static double bgl_strtof(const char* start, const char* end);


bool bgl_file_parser_parse_file(const char* path, BglFileParserCallback callback, void* userData) {
    char* data;
    size_t size;
    if (!bgl_read_file(path, &data, &size)) {
        BGL_LOG_E("failed to read file %s", path);
        return false;
    }

    BglTokenizer* fileTokenizer = bgl_tokenizer_create(data, size, "\n");
    BglTokenizer* lineTokenizer = bgl_tokenizer_create(NULL, 0, " ");
    BglToken line, token, weight;

    // iterate over lines
    while (bgl_tokenizer_next(fileTokenizer, &line)) {
        assert(line.end >= line.start);
        size_t lineLen = line.end - line.start;

        // trim trailing \r left over from CRLF line endings
        if (lineLen > 0 && line.start[lineLen - 1] == '\r') {
            lineLen--;
        }

        // skip empty lines and lines starting with #
        if (lineLen == 0 || line.start[0] == '#') {
            continue;
        }

        bgl_tokenizer_swap(lineTokenizer, line.start, lineLen);
        if (bgl_tokenizer_next(lineTokenizer, &token) && bgl_tokenizer_next(lineTokenizer, &weight)) {
            // successfuly got token and double
            assert(token.end >= token.start);
            double fweight = bgl_strtof(weight.start, weight.end);
            callback(token.start, token.end - token.start, fweight, userData);
        }
    }

    // destroy tokenizers
    bgl_tokenizer_destroy(fileTokenizer);
    bgl_tokenizer_destroy(lineTokenizer);

    // free file data
    BGL_FREE(data);

    BGL_LOG_T("parsed file %s", path);
    return true;
}

static double bgl_strtof(const char* start, const char* end) {
    assert(end >= start);

    char buff[16];
    size_t len = (size_t)(end - start);
    assert(sizeof(buff) > len);

    memcpy_s(buff, sizeof(buff), start, len);
    buff[len] = '\0';

    return strtof(buff, NULL);
}
