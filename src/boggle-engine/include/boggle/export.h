#ifndef BOGGLE_EXPORT_H
#define BOGGLE_EXPORT_H

#if defined(_WIN32) || defined(__CYGWIN__)
#  if defined(BOGGLE_BUILDING_DLL)
#    define BOGGLE_API __declspec(dllexport)
#  else
#    define BOGGLE_API __declspec(dllimport)
#  endif
#elif defined(__GNUC__) && (__GNUC__ >= 4)
#  define BOGGLE_API __attribute__((visibility("default")))
#else
#  define BOGGLE_API
#endif

#endif /* BOGGLE_EXPORT_H */
