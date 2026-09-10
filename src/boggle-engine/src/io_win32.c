#include <boggle/io.h>

#include <windows.h>

#include <boggle/alloc.h>
#include <boggle/log.h>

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

    HANDLE file = CreateFileA(
        path,
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );
    if (file == INVALID_HANDLE_VALUE) {
        BGL_LOG_E("failed to open '%s' (error %lu)", path, GetLastError());
        return false;
    }

    LARGE_INTEGER size;
    if (!GetFileSizeEx(file, &size) || size.QuadPart < 0) {
        BGL_LOG_E("failed to query size of '%s' (error %lu)", path, GetLastError());
        CloseHandle(file);
        return false;
    }

    size_t byte_count = (size_t)size.QuadPart;
    char* buffer = (char*)BGL_MALLOC(byte_count);
    if (buffer == NULL) {
        BGL_LOG_E("failed to allocate %zu bytes for '%s'", byte_count, path);
        CloseHandle(file);
        return false;
    }

    size_t total_read = 0;
    while (total_read < byte_count) {
        size_t remaining = byte_count - total_read;
        DWORD chunk = remaining > MAXDWORD ? MAXDWORD : (DWORD)remaining;
        DWORD read = 0;
        if (!ReadFile(file, buffer + total_read, chunk, &read, NULL)) {
            BGL_LOG_E("failed to read '%s' (error %lu)", path, GetLastError());
            BGL_FREE(buffer);
            CloseHandle(file);
            return false;
        }
        if (read == 0) {
            break;
        }
        total_read += read;
    }

    CloseHandle(file);

    *out_data = buffer;
    if (out_size != NULL) {
        *out_size = total_read;
    }

    BGL_LOG_T("read %zu bytes from '%s'", total_read, path);
    return true;
}

bool bgl_file_exists(const char* path) {
    if (path == NULL) return false;

    DWORD dwAttrib = GetFileAttributes(path);

    // not invalid attributes, not a directory
    return (dwAttrib != INVALID_FILE_ATTRIBUTES && !(dwAttrib & FILE_ATTRIBUTE_DIRECTORY));
}
