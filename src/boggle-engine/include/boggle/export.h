
#ifndef BGL_EXPORT_H
#define BGL_EXPORT_H

/**
 * BGL_API marks the public API of the engine.
 *
 * - Windows + BGL_SHARED (defined by CMake when building or using the shared
 *   library): dllexport while building the DLL (BGL_BUILDING_DLL), dllimport
 *   when using it.
 * - Windows without BGL_SHARED (static build, e.g. the SAE Makefile which adds
 *   no -D flags): empty.
 * - Other compilers/platforms: default visibility on GCC/Clang, empty otherwise.
 */
#if defined(_WIN32) || defined(__CYGWIN__)
#  if defined(BGL_SHARED)
#    if defined(BGL_BUILDING_DLL)
#      define BGL_API __declspec(dllexport)
#    else
#      define BGL_API __declspec(dllimport)
#    endif
#  else
#    define BGL_API
#  endif
#elif defined(__GNUC__) && (__GNUC__ >= 4)
#  define BGL_API __attribute__((visibility("default")))
#else
#  define BGL_API
#endif

#endif /* BGL_EXPORT_H */
