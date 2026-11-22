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

enable_testing()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# --- Sources & headers -------------------------------------------------------

set(BOGGLE_LIB_SOURCES
    src/grid.c
    src/dictionary.c
    src/validator.c
    src/solver.c
    src/scoring.c
    src/trie.c
    src/lex.c
    src/log.c
    src/alloc.c
    src/tokenizer.c
    src/random.c
    src/file_parser.c
    src/vector.c
    src/grid_parser.c
    src/io.c
    src/author.c
    src/app.c
    src/parse.c
    src/frequency.c
)

set(BOGGLE_LIB_HEADERS
    include/boggle/boggle.h
    include/boggle/export.h
    include/boggle/grid.h
    include/boggle/dictionary.h
    include/boggle/validator.h
    include/boggle/solver.h
    include/boggle/score.h
    include/boggle/log.h
    include/boggle/alloc.h
    include/boggle/io.h
    include/boggle/tokenizer.h
    include/boggle/random.h
    include/boggle/vector.h
    include/boggle/grid_parser.h
    include/boggle/author.h
    include/boggle/app.h
    include/boggle/parse.h
    include/boggle/word.h
    include/boggle/frequency.h
    include/boggle/exit_codes.h
    src/trie.h
    src/lex.h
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
    OUTPUT_NAME "boggle"
)

# libm is a separate library on Unix (round() in scoring.c); the Makefile build passes -lm.
if(UNIX)
    target_link_libraries(boggle PRIVATE m)
endif()

# BGL_SHARED is PUBLIC so everything linking the DLL (CLI, tests) sees the
# dllimport declarations; the SAE Makefile build doesn't define it (static build).
target_compile_definitions(boggle
    PUBLIC
        BGL_SHARED
    PRIVATE
        BGL_BUILDING_DLL
        $<$<CONFIG:Debug>:BGL_HOOK_ALLOC>
)

# --- boggle_cli: CLI executable -----------------------------------------
# Command-line front-end used to exercise the engine directly (grid
# generation, word checking, solving, scoring) without going through
# the web server.

add_executable(boggle_cli
    src/cli/main.c
    src/cli/args.c
    src/cli/commands/common.c
    src/cli/commands/generate.c
    src/cli/commands/validate.c
    src/cli/commands/solve.c
    src/cli/commands/play.c
)

target_link_libraries(boggle_cli PRIVATE boggle)

target_compile_definitions(boggle_cli PRIVATE
    $<$<CONFIG:Debug>:BGL_HOOK_ALLOC>
)

# --- test_trie: trie unit test ------------------------------------------
# Exercises the private trie (src/trie.h) directly via the shared library.

add_executable(test_trie
    tests/test_trie.c
)

target_include_directories(test_trie PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(test_trie PRIVATE boggle)

add_test(NAME trie COMMAND test_trie)

add_executable(test_lex
    tests/test_lex.c
)

target_include_directories(test_lex PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(test_lex PRIVATE boggle)
target_compile_definitions(test_lex PRIVATE
    BGL_TEST_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    $<$<CONFIG:Debug>:BGL_HOOK_ALLOC>
)

add_test(NAME lex COMMAND test_lex)

# --- test_grid / test_dictionary: unit tests -----------------------------

add_executable(test_grid
    tests/test_grid.c
)
target_link_libraries(test_grid PRIVATE boggle)
add_test(NAME grid COMMAND test_grid)

add_executable(test_dictionary
    tests/test_dictionary.c
)
target_link_libraries(test_dictionary PRIVATE boggle)
target_compile_definitions(test_dictionary PRIVATE
    BGL_TEST_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
)
add_test(NAME dictionary COMMAND test_dictionary)

add_executable(test_validator
    tests/test_validator.c
)
target_link_libraries(test_validator PRIVATE boggle)
target_compile_definitions(test_validator PRIVATE
    BGL_TEST_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
)
add_test(NAME validator COMMAND test_validator)

add_executable(test_solver
    tests/test_solver.c
)
target_link_libraries(test_solver PRIVATE boggle)
target_compile_definitions(test_solver PRIVATE
    BGL_TEST_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    $<$<CONFIG:Debug>:BGL_HOOK_ALLOC>
)
add_test(NAME solver COMMAND test_solver)

add_executable(test_score
    tests/test_score.c
)
target_link_libraries(test_score PRIVATE boggle)
target_compile_definitions(test_score PRIVATE
    $<$<CONFIG:Debug>:BGL_HOOK_ALLOC>
)
add_test(NAME score COMMAND test_score)

add_executable(test_author
    tests/test_author.c
)
target_link_libraries(test_author PRIVATE boggle)
add_test(NAME author COMMAND test_author)

add_executable(test_frequency
    tests/test_frequency.c
)
target_link_libraries(test_frequency PRIVATE boggle)
target_compile_definitions(test_frequency PRIVATE
    BGL_TEST_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    $<$<CONFIG:Debug>:BGL_HOOK_ALLOC>
)
add_test(NAME frequency COMMAND test_frequency)

add_executable(test_parse
    tests/test_parse.c
)
target_link_libraries(test_parse PRIVATE boggle)
add_test(NAME parse COMMAND test_parse)

add_executable(test_vector
    tests/test_vector.c
)
target_link_libraries(test_vector PRIVATE boggle)
target_compile_definitions(test_vector PRIVATE
    $<$<CONFIG:Debug>:BGL_HOOK_ALLOC>
)
add_test(NAME vector COMMAND test_vector)

# --- test_args: CLI argument-parsing unit test ---------------------------
# args.c isn't part of the boggle library -- it's only ever compiled into
# boggle_cli -- so this test pulls it in directly, same as boggle_cli does.

add_executable(test_args
    tests/test_args.c
    src/cli/args.c
)
target_link_libraries(test_args PRIVATE boggle)
target_compile_definitions(test_args PRIVATE
    BGL_TEST_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    $<$<CONFIG:Debug>:BGL_HOOK_ALLOC>
)
add_test(NAME args COMMAND test_args)

add_executable(test_grid_parser
    tests/test_grid_parser.c
)
target_link_libraries(test_grid_parser PRIVATE boggle)
target_compile_definitions(test_grid_parser PRIVATE
    BGL_TEST_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    $<$<CONFIG:Debug>:BGL_HOOK_ALLOC>
)
add_test(NAME grid_parser COMMAND test_grid_parser)

# --- SAE L1 executables (apps/*.c) -------------------------------------
# The deliverable is built by the hand-written Makefile (see build_sae.py).
# This option also builds the same apps/*.c from CMake, linked against the
# shared library, mainly so they appear in compile_commands.json for clangd
# and can be built from the IDE. One executable per apps/<name>.c.

option(BOGGLE_BUILD_SAE_APPS "Also build the SAE L1 executables from apps/*.c" ON)

set(BOGGLE_SAE_APP_TARGETS)
if(BOGGLE_BUILD_SAE_APPS)
    file(GLOB BOGGLE_SAE_APP_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/apps/*.c)

    foreach(_app_source IN LISTS BOGGLE_SAE_APP_SOURCES)
        get_filename_component(_app_name ${_app_source} NAME_WE)

        add_executable(${_app_name} ${_app_source})
        target_link_libraries(${_app_name} PRIVATE boggle)

        list(APPEND BOGGLE_SAE_APP_TARGETS ${_app_name})
    endforeach()
endif()

# --- Warnings -----------------------------------------------------------

foreach(_boggle_target boggle boggle_cli test_trie test_grid test_dictionary test_validator test_solver test_score test_author test_frequency test_parse test_vector test_args test_grid_parser ${BOGGLE_SAE_APP_TARGETS})
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${_boggle_target} PRIVATE -Wall -Wextra -Wpedantic)
    elseif(CMAKE_C_COMPILER_ID STREQUAL "MSVC")
        target_compile_options(${_boggle_target} PRIVATE /W4)
        target_compile_definitions(${_boggle_target} PRIVATE _CRT_SECURE_NO_WARNINGS)
    endif()
endforeach()

# the professor's Makefile builds with -Werror, do the same for the apps so
# warnings are caught from the CMake build too
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    foreach(_app_target ${BOGGLE_SAE_APP_TARGETS})
        target_compile_options(${_app_target} PRIVATE -Werror)
    endforeach()
endif()

# NOTE: test_trie, test_grid, test_dictionary, and test_validator are
# wired up; the solver/score tests/*.c files are still empty placeholders.
# Add a test executable per file the same way once they have content.
