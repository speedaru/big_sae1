#ifndef BGL_APP_H
#define BGL_APP_H

#include <stdbool.h>

#include <boggle/export.h>
#include <boggle/exit_codes.h>

BGL_API bool bgl_app_begin(int argc, const char** argv);

BGL_API int bgl_app_end(BglExit code);

#endif /* BGL_APP_H */
