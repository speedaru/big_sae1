#include <boggle/io.h>

#include <errno.h>
#include <string.h>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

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

    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        BGL_LOG_E("failed to open '%s' (%s)", path, strerror(errno));
        return false;
    }

    struct stat st;
    if (fstat(fd, &st) != 0) {
        BGL_LOG_E("failed to stat '%s' (%s)", path, strerror(errno));
        close(fd);
        return false;
    }

    size_t byte_count = (size_t)st.st_size;
    char* buffer = (char*)BGL_MALLOC(byte_count);
    if (buffer == NULL) {
        BGL_LOG_E("failed to allocate %zu bytes for '%s'", byte_count, path);
        close(fd);
        return false;
    }

    size_t total_read = 0;
    while (total_read < byte_count) {
        ssize_t n = read(fd, buffer + total_read, byte_count - total_read);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            BGL_LOG_E("failed to read '%s' (%s)", path, strerror(errno));
            BGL_FREE(buffer);
            close(fd);
            return false;
        }
        if (n == 0) {
            break;
        }
        total_read += (size_t)n;
    }

    close(fd);

    *out_data = buffer;
    if (out_size != NULL) {
        *out_size = total_read;
    }

    BGL_LOG_T("read %zu bytes from '%s'", total_read, path);
    return true;
}

bool bgl_file_exists(const char* path) {
    if (path == NULL) return false;

    return access(path, F_OK) == 0;
}
