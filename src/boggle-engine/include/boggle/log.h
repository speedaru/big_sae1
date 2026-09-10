#ifndef BGL_LOG_H
#define BGL_LOG_H

#include <stdarg.h>
#include <stdbool.h>

#include "boggle/export.h"

/* override with -D<NAME>=0/1 the compiler command */
#ifndef BGL_LOG_TO_CONSOLE
#define BGL_LOG_TO_CONSOLE 1
#endif
#ifndef BGL_LOG_TO_FILE
#define BGL_LOG_TO_FILE 1
#endif
#ifndef BGL_LOG_SHOW_TIME
#define BGL_LOG_SHOW_TIME 0
#endif
#ifndef BGL_LOG_SHOW_FILE
#define BGL_LOG_SHOW_FILE 1
#endif
#ifndef BGL_LOG_SHOW_FUNC
#define BGL_LOG_SHOW_FUNC 1
#endif
#ifndef BGL_LOG_SPACES_PER_INDENT
#define BGL_LOG_SPACES_PER_INDENT 2
#endif

typedef enum {
    BGL_LOG_NONE  = 0,
    BGL_LOG_TRACE = 1 << 0,
    BGL_LOG_DEBUG = 1 << 1,
    BGL_LOG_INFO  = 1 << 2,
    BGL_LOG_WARN  = 1 << 3,
    BGL_LOG_ERROR = 1 << 4,
    BGL_LOG_ALL   = BGL_LOG_TRACE | BGL_LOG_DEBUG | BGL_LOG_INFO | BGL_LOG_WARN | BGL_LOG_ERROR
} BglLogLevel;

const char* bgl_log_level_name(BglLogLevel level);

BGL_API void bgl_log_init(const char* filename, BglLogLevel allowed_levels);
BGL_API void bgl_log_shutdown(void);

BGL_API void bgl_log_pause(void);
BGL_API void bgl_log_unpause(void);
BGL_API bool bgl_log_is_paused(void);

/* use BGL_LOG_* macros instead of calling these directly */
BGL_API void bgl_log_output(BglLogLevel level, const char* file, int line, const char* func, const char* fmt, ...);
BGL_API void bgl_log_output_v(BglLogLevel level, const char* file, int line, const char* func, const char* fmt, va_list args);

/* undecorated output */
BGL_API void bgl_log_raw(const char* fmt, ...);
BGL_API void bgl_log_raw_v(const char* fmt, va_list args);

/* used by BGL_LOG_SCOPE() prefer the macro over calling these directly */
BGL_API void bgl_log_scope_enter(const char* file, int line, const char* func);
BGL_API void bgl_log_scope_exit(const char* file, int line, const char* func);

#define BGL_LOG_T(...) bgl_log_output(BGL_LOG_TRACE, __FILE__, __LINE__, __func__, __VA_ARGS__)
#define BGL_LOG_D(...) bgl_log_output(BGL_LOG_DEBUG, __FILE__, __LINE__, __func__, __VA_ARGS__)
#define BGL_LOG_I(...) bgl_log_output(BGL_LOG_INFO,  __FILE__, __LINE__, __func__, __VA_ARGS__)
#define BGL_LOG_W(...) bgl_log_output(BGL_LOG_WARN,  __FILE__, __LINE__, __func__, __VA_ARGS__)
#define BGL_LOG_E(...) bgl_log_output(BGL_LOG_ERROR, __FILE__, __LINE__, __func__, __VA_ARGS__)

/* logs entry/exit of the block that follows and indents everything
 * example:
 *   void bgl_solve(...) {
 *       BGL_LOG_SCOPE() {
 *           ... body ...
 *       }
 *   }
 */
#define BGL_LOG_SCOPE() \
    for (int _bgl_scope_i = (bgl_log_scope_enter(__FILE__, __LINE__, __func__), 0); \
         _bgl_scope_i < 1; \
         _bgl_scope_i++, bgl_log_scope_exit(__FILE__, __LINE__, __func__))

#define BGL_LOG_PAUSE()   bgl_log_pause()
#define BGL_LOG_UNPAUSE() bgl_log_unpause()

#endif /* BGL_LOG_H */
