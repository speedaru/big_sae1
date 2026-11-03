#include <boggle/frequency.h>
#include <ctype.h>
#include <limits.h>
#include <string.h>

#include <boggle/alloc.h>
#include <boggle/io.h>
#include <boggle/log.h>

static const char* skip_blanks(const char* it, const char* end);

static bool is_comment_or_empty(const char* it, const char* end);

// parses one line [start, end) into out, returns an error message or NULL
static const char* parse_line(const char* start, const char* end, BglLetterFreq* out);

static const char* parse_letters(const char** it, const char* end, BglLetter* out);

static const char* parse_weight(const char** it, const char* end, int* out);

static bool same_letters(const BglLetterFreq* a, const BglLetterFreq* b);


bool bgl_freq_parse(const char* buff, size_t length, BglVector* out) {
    if (!buff || !length || !bgl_vec_valid(out)) {
        BGL_LOG_E("can't parse frequencies, buffer is empty or output vector is invalid");
        return false;
    }

    const size_t initialSize = out->size;
    const char* end = buff + length;
    size_t lineNumber = 0;

    for (const char* lineStart = buff; lineStart < end;) {
        lineNumber++;

        const char* lineEnd = lineStart;
        while (lineEnd < end && *lineEnd != '\n') {
            lineEnd++;
        }
        const char* next = lineEnd < end ? lineEnd + 1 : end;

        // trim \r from CRLF
        if (lineEnd > lineStart && *(lineEnd - 1) == '\r') {
            lineEnd--;
        }

        if (!is_comment_or_empty(lineStart, lineEnd)) {
            BglLetterFreq entry;
            const char* error = parse_line(lineStart, lineEnd, &entry);

            for (size_t i = 0; !error && i < out->size; i++) {
                if (same_letters((const BglLetterFreq*)bgl_vec_at(out, i), &entry)) {
                    error = "letters are defined twice";
                }
            }

            if (error) {
                BGL_LOG_E("frequencies line %zu: %s", lineNumber, error);
                out->size = initialSize;
                return false;
            }

            bgl_vec_push_back(out, &entry);
        }

        lineStart = next;
    }

    if (out->size == initialSize) {
        BGL_LOG_E("frequencies have no entry");
        return false;
    }

    return true;
}

BglVector bgl_freq_file_parse(const char* path) {
    BglVector vec = bgl_vec_create(sizeof(BglLetterFreq), 64);
    if (!bgl_vec_valid(&vec)) {
        return vec;
    }

    char* data;
    size_t length;
    if (!bgl_read_file(path, &data, &length)) {
        bgl_vec_destroy(&vec);
        return vec;
    }

    bool parsed = bgl_freq_parse(data, length, &vec);
    BGL_FREE(data);

    if (!parsed) {
        // return invalid vector on failure
        bgl_vec_destroy(&vec);
    }
    return vec;
}


static const char* skip_blanks(const char* it, const char* end) {
    while (it < end && (*it == ' ' || *it == '\t')) {
        it++;
    }
    return it;
}

static bool is_comment_or_empty(const char* it, const char* end) {
    it = skip_blanks(it, end);
    return it == end || *it == '#';
}

static const char* parse_line(const char* start, const char* end, BglLetterFreq* out) {
    const char* it = skip_blanks(start, end);

    *out = (BglLetterFreq){ .weight = 0 };

    const char* error = parse_letters(&it, end, &out->letter);
    if (error) {
        return error;
    }

    it = skip_blanks(it, end);
    error = parse_weight(&it, end, &out->weight);
    if (error) {
        return error;
    }

    if (skip_blanks(it, end) != end) {
        return "unexpected text after the weight";
    }
    return NULL;
}

static const char* parse_letters(const char** it, const char* end, BglLetter* out) {
    int count = 0;

    while (*it < end && isalpha((unsigned char)**it)) {
        if (count == BGL_LETTER_MAX_LEN) {
            return "too many letters in a cell (2 max)";
        }
        out->letters[count++] = (char)toupper((unsigned char)**it);
        (*it)++;
    }

    if (count == 0) {
        return "expected a letter";
    }

    out->letters[count] = '\0';
    return NULL;
}

static const char* parse_weight(const char** it, const char* end, int* out) {
    if (*it == end || !isdigit((unsigned char)**it)) {
        return "expected a positive integer weight";
    }

    int weight = 0;
    while (*it < end && isdigit((unsigned char)**it)) {
        int digit = **it - '0';
        if (weight > (INT_MAX - digit) / 10) {
            return "weight is too large";
        }
        weight = weight * 10 + digit;
        (*it)++;
    }

    if (weight == 0) {
        return "weight must be positive";
    }

    *out = weight;
    return NULL;
}

static bool same_letters(const BglLetterFreq* a, const BglLetterFreq* b) {
    return strcmp(a->letter.letters, b->letter.letters) == 0;
}
