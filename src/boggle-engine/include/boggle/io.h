#ifndef BGL_IO_H
#define BGL_IO_H

#include <stdbool.h>
#include <stddef.h>

#include <boggle/export.h>

BGL_API bool bgl_read_file(const char* path, char** out_data, size_t* out_size);

BGL_API bool bgl_write_file(const char* path, const void* data, size_t size);

BGL_API bool bgl_file_exists(const char* path);

#endif /* BGL_IO_H */
