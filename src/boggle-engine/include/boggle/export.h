#ifndef BGL_EXPORT_H
#define BGL_EXPORT_H

#if defined(_WIN32) || defined(__CYGWIN__)
#  if defined(BGL_BUILDING_DLL)
#    define BGL_API __declspec(dllexport)
#  else
#    define BGL_API __declspec(dllimport)
#  endif
#elif defined(__GNUC__) && (__GNUC__ >= 4)
#  define BGL_API __attribute__((visibility("default")))
#else
#  define BGL_API
#endif

#endif /* BGL_EXPORT_H */
