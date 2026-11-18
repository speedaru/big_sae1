#include <boggle/file_parser.h>
#include <assert.h>
#include <memory.h>
#include <stdlib.h>

#include <boggle/alloc.h>
#include <boggle/log.h>
#include <boggle/io.h>
#include <boggle/tokenizer.h>

#define DEFAULT_WEIGHT 1.0

// parses a weight, returns the default weight if the token is not a number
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

        // skip empty lines, comments and lines starting with a space
        if (lineLen == 0 || line.start[0] == '#' || line.start[0] == ' ') {
            continue;
        }

        bgl_tokenizer_swap(lineTokenizer, line.start, lineLen);
        if (bgl_tokenizer_next(lineTokenizer, &token)) {
            assert(token.end >= token.start);

            // the weight is optional, anything after the word that is not a number is a comment
            double fweight = DEFAULT_WEIGHT;
            if (bgl_tokenizer_next(lineTokenizer, &weight)) {
                fweight = bgl_strtof(weight.start, weight.end);
            }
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

    char buff[32];
    size_t len = (size_t)(end - start);
    if (len == 0 || len >= sizeof(buff)) {
        return DEFAULT_WEIGHT;
    }

    memcpy(buff, start, len);
    buff[len] = '\0';

    char* parsedEnd;
    double value = strtod(buff, &parsedEnd);
    return parsedEnd == buff + len ? value : DEFAULT_WEIGHT;
}
