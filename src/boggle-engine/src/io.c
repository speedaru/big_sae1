#include <boggle/io.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <boggle/alloc.h>
#include <boggle/log.h>

#define READ_INITIAL_CAPACITY 4096

bool bgl_read_file(const char* path, char** out_data, size_t* out_size) {
    if (out_data == NULL) {
        return false;
    }
    *out_data = NULL;
    if (out_size != NULL) {
        *out_size = 0;
    }

    if (path == NULL) {
        BGL_LOG_E("path can't be NULL");
        return false;
    }

    // binary mode for newline translation
    FILE* file = fopen(path, "rb");
    if (file == NULL) {
        BGL_LOG_E("failed to open '%s' (%s)", path, strerror(errno));
        return false;
    }

    size_t capacity = READ_INITIAL_CAPACITY;
    size_t size = 0;
    char* buffer = (char*)BGL_MALLOC(capacity);
    if (buffer == NULL) {
        BGL_LOG_E("failed to allocate %zu bytes for '%s'", capacity, path);
        fclose(file);
        return false;
    }

    while (true) {
        if (size == capacity) {
            if (capacity > SIZE_MAX / 2) {
                BGL_LOG_E("'%s' is too large", path);
                BGL_FREE(buffer);
                fclose(file);
                return false;
            }

            size_t newCapacity = capacity * 2;
            char* grown = (char*)BGL_REALLOC(buffer, newCapacity);
            if (grown == NULL) {
                BGL_LOG_E("failed to allocate %zu bytes for '%s'", newCapacity, path);
                BGL_FREE(buffer);
                fclose(file);
                return false;
            }

            buffer = grown;
            capacity = newCapacity;
        }

        size_t count = fread(buffer + size, 1, capacity - size, file);
        if (count == 0) {
            break; // EOF or read error
        }
        size += count;
    }

    if (ferror(file)) {
        BGL_LOG_E("failed to read '%s'", path);
        BGL_FREE(buffer);
        fclose(file);
        return false;
    }

    fclose(file);

    *out_data = buffer;
    if (out_size != NULL) {
        *out_size = size;
    }

    BGL_LOG_T("read %zu bytes from '%s'", size, path);
    return true;
}

bool bgl_write_file(const char* path, const void* data, size_t size) {
    if (path == NULL || (data == NULL && size > 0)) {
        BGL_LOG_E("path and data can't be NULL");
        return false;
    }

    // binary mode for newline translation
    FILE* file = fopen(path, "wb");
    if (file == NULL) {
        BGL_LOG_E("failed to open '%s' for writing (%s)", path, strerror(errno));
        return false;
    }

    bool ok = size == 0 || fwrite(data, 1, size, file) == size;
    if (fclose(file) != 0) {
        ok = false;
    }

    if (!ok) {
        BGL_LOG_E("failed to write '%s'", path);
        return false;
    }

    BGL_LOG_T("wrote %zu bytes to '%s'", size, path);
    return true;
}

bool bgl_file_exists(const char* path) {
    if (path == NULL) {
        return false;
    }

    FILE* file = fopen(path, "rb");
    if (file == NULL) {
        return false;
    }

    char probe;
    size_t count = fread(&probe, 1, 1, file);
    (void)count;
    bool readable = !ferror(file);

    fclose(file);
    return readable;
}
