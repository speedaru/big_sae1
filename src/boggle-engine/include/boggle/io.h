#ifndef BGL_IO_H
#define BGL_IO_H

#include <stdbool.h>
#include <stddef.h>

#include <boggle/export.h>

/**
 * @brief reads file at path into a newly allocated non null-terminated buffer
 *
 * @param out_data receives a buffer allocated with BGL_MALLOC, BGL_FREE to free
 * @param out_size if not NULL, receives the number of bytes read
 * @return true on success, false on failure
 */
BGL_API bool bgl_read_file(const char* path, char** out_data, size_t* out_size);

/**
 * @brief writes size bytes of data to the file at path (binary mode), replacing the file if it exists
 * @return true on success, false on failure
 */
BGL_API bool bgl_write_file(const char* path, const void* data, size_t size);

BGL_API bool bgl_file_exists(const char* path);

#endif /* BGL_IO_H */
