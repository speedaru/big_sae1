cmake_minimum_required(VERSION 3.15)

project(boggle-engine
    VERSION 0.1.0
    DESCRIPTION "Boggle game engine: grid generation, word validation, solver, scoring"
    LANGUAGES C
)

# --- Global settings --------------------------------------------------------

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "RelWithDebInfo" "MinSizeRel")
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# --- Sources & headers -------------------------------------------------------

set(BOGGLE_LIB_SOURCES
    src/grid.c
    src/dictionary.c
    src/validator.c
    src/solver.c
    src/score.c
    src/trie.c
)

set(BOGGLE_LIB_HEADERS
    include/boggle/boggle.h
    include/boggle/export.h
    include/boggle/grid.h
    include/boggle/dictionary.h
    include/boggle/validator.h
    include/boggle/solver.h
    include/boggle/score.h
    src/trie.h
)

# --- boggle: shared library ---------------------------------------------
# Public engine API (grid generation, word validation, solving, scoring),
# built as a dynamic library so the L3 web server (PHP) can call into it,
# e.g. via FFI. Symbols are exported automatically on Windows even before
# include/boggle/export.h grows explicit dllexport/visibility macros.

add_library(boggle SHARED
    ${BOGGLE_LIB_SOURCES}
    ${BOGGLE_LIB_HEADERS}
)

target_include_directories(boggle
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

set_target_properties(boggle PROPERTIES
    C_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
    WINDOWS_EXPORT_ALL_SYMBOLS ON
    OUTPUT_NAME "boggle"
)

target_compile_definitions(boggle PRIVATE BOGGLE_BUILDING_DLL)

# --- boggle_cli: CLI executable -----------------------------------------
# Command-line front-end used to exercise the engine directly (grid
# generation, word checking, solving, scoring) without going through
# the web server.

add_executable(boggle_cli
    src/cli/main.c
)

target_link_libraries(boggle_cli PRIVATE boggle)

# --- Warnings -----------------------------------------------------------

foreach(_boggle_target boggle boggle_cli)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${_boggle_target} PRIVATE -Wall -Wextra -Wpedantic)
    elseif(CMAKE_C_COMPILER_ID STREQUAL "MSVC")
        target_compile_options(${_boggle_target} PRIVATE /W4)
    endif()
endforeach()

# NOTE: tests/ is not wired up to this build yet (its files are still
# empty placeholders). Once they have content, add a test executable
# per file, linked against `boggle`, and register them with add_test().
