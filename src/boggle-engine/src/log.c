#include "boggle/log.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static FILE* s_log_file = NULL;
static BglLogLevel s_allowed_levels = BGL_LOG_ALL & ~BGL_LOG_TRACE;
static int s_indent_level = 0;
static bool s_paused = false;

static const char* log_basename(const char* path) {
    const char* slash = strrchr(path, '/');
    const char* backslash = strrchr(path, '\\');
    const char* last = slash;
    if (backslash != NULL && (last == NULL || backslash > last)) {
        last = backslash;
    }
    return last != NULL ? last + 1 : path;
}

static int append(char* buf, size_t buf_size, int offset, const char* fmt, ...) {
    if (offset < 0 || (size_t)offset >= buf_size) {
        return offset;
    }

    va_list args;
    va_start(args, fmt);
    int written = vsnprintf(buf + offset, buf_size - (size_t)offset, fmt, args);
    va_end(args);

    if (written < 0) {
        return offset;
    }
    int new_offset = offset + written;
    return new_offset < (int)buf_size ? new_offset : (int)buf_size - 1;
}

const char* bgl_log_level_name(BglLogLevel level) {
    switch (level) {
        case BGL_LOG_TRACE: return "TRACE";
        case BGL_LOG_DEBUG: return "DEBUG";
        case BGL_LOG_INFO:  return "INFO";
        case BGL_LOG_WARN:  return "WARN";
        case BGL_LOG_ERROR: return "ERROR";
        default:            return "?";
    }
}

void bgl_log_init(const char* filename, BglLogLevel allowed_levels) {
    s_allowed_levels = allowed_levels;

#if BGL_LOG_TO_FILE
    if (filename != NULL) {
        s_log_file = fopen(filename, "w");
    }
#else
    (void)filename;
#endif
}

void bgl_log_shutdown(void) {
    if (s_log_file != NULL) {
        fclose(s_log_file);
        s_log_file = NULL;
    }
}

void bgl_log_pause(void) {
    s_paused = true;
}

void bgl_log_unpause(void) {
    s_paused = false;
}

bool bgl_log_is_paused(void) {
    return s_paused;
}

void bgl_log_output_v(BglLogLevel level, const char* file, int line, const char* func, const char* fmt, va_list args) {
    if (s_paused || !(s_allowed_levels & level)) {
        return;
    }

    char message[1024];
    vsnprintf(message, sizeof(message), fmt, args);

    char prefix[256];
    prefix[0] = '\0';
    int offset = 0;

#if BGL_LOG_SHOW_TIME
    {
        time_t now = time(NULL);
        struct tm* tm_info = localtime(&now);
        offset += (int)strftime(prefix + offset, sizeof(prefix) - (size_t)offset, "[%Y-%m-%d %H:%M:%S] ", tm_info);
    }
#endif

    offset = append(prefix, sizeof(prefix), offset, "[%s] ", bgl_log_level_name(level));

#if BGL_LOG_SHOW_FILE
    offset = append(prefix, sizeof(prefix), offset, "[%s:%d] ", log_basename(file), line);
#else
    (void)file;
    (void)line;
#endif

#if BGL_LOG_SHOW_FUNC
    offset = append(prefix, sizeof(prefix), offset, "[%s] ", func);
#else
    (void)func;
#endif

    int indent = s_indent_level * BGL_LOG_SPACES_PER_INDENT;

#if BGL_LOG_TO_CONSOLE
    {
        FILE* stream = (level == BGL_LOG_ERROR || level == BGL_LOG_WARN) ? stderr : stdout;
        fprintf(stream, "%*s%s%s\n", indent, "", prefix, message);
    }
#endif

#if BGL_LOG_TO_FILE
    if (s_log_file != NULL) {
        fprintf(s_log_file, "%*s%s%s\n", indent, "", prefix, message);
        fflush(s_log_file);
    }
#endif
}

void bgl_log_output(BglLogLevel level, const char* file, int line, const char* func, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    bgl_log_output_v(level, file, line, func, fmt, args);
    va_end(args);
}

void bgl_log_raw_v(const char* fmt, va_list args) {
    if (s_paused) {
        return;
    }

#if BGL_LOG_TO_CONSOLE
    {
        va_list console_args;
        va_copy(console_args, args);
        vprintf(fmt, console_args);
        va_end(console_args);
    }
#endif

#if BGL_LOG_TO_FILE
    if (s_log_file != NULL) {
        va_list file_args;
        va_copy(file_args, args);
        vfprintf(s_log_file, fmt, file_args);
        va_end(file_args);
        fflush(s_log_file);
    }
#endif
}

void bgl_log_raw(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    bgl_log_raw_v(fmt, args);
    va_end(args);
}

void bgl_log_scope_enter(const char* file, int line, const char* func) {
    bgl_log_output(BGL_LOG_INFO, file, line, func, ">> %s", func);
    s_indent_level++;
}

void bgl_log_scope_exit(const char* file, int line, const char* func) {
    s_indent_level--;
    bgl_log_output(BGL_LOG_INFO, file, line, func, "<< %s", func);
}
