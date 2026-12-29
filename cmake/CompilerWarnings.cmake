# Compiler warnings for reshuffle's own targets (library, tests, demos and benchmarks), controlled by RESHUFFLE_WARNINGS.
#
# Warnings are added per target as PRIVATE compile options: they apply only when compiling that target's own sources,
# never propagate to users of the library, and do not affect third-party code built as part of the project (e.g.,
# COSTA). Headers of imported dependencies (e.g., from Conan) are included as system headers, so their warnings are
# not reported either.
# With RESHUFFLE_CLANG_TIDY, clang-tidy also runs on each source file of these targets as it is compiled, with the
# checks of the repository's .clang-tidy. Its findings are reported as warnings and do not stop the build, unless
# CMAKE_COMPILE_WARNING_AS_ERROR is on (as in CI). Headers are checked only if they belong to the project, without the
# vendored mdspan.hpp. A header's findings are reported for every file that includes it.
if (RESHUFFLE_CLANG_TIDY)
    find_program(RESHUFFLE_CLANG_TIDY_EXECUTABLE NAMES clang-tidy REQUIRED)
    message(STATUS "clang-tidy runs while compiling: ${RESHUFFLE_CLANG_TIDY_EXECUTABLE}")

    set(RESHUFFLE_CLANG_TIDY_COMMAND
            "${RESHUFFLE_CLANG_TIDY_EXECUTABLE}"
            "--header-filter=^${PROJECT_SOURCE_DIR}/(include|src|tests|demos|benchmarks)/"
            "--exclude-header-filter=/mdspan\\.hpp$")
    if (CMAKE_COMPILE_WARNING_AS_ERROR)
        list(APPEND RESHUFFLE_CLANG_TIDY_COMMAND "--warnings-as-errors=*")
    endif ()

    # On Linux, clang-tidy looks for libstdc++ in the newest GCC installation it finds, which may not be the compiler's
    # (or may have no C++ headers at all, e.g. when only some packages of a newer GCC are installed). Point it to the
    # installation of the GCC that compiles the project
    if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
        execute_process(COMMAND "${CMAKE_CXX_COMPILER}" -print-libgcc-file-name
                OUTPUT_VARIABLE RESHUFFLE_LIBGCC_FILE OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
        cmake_path(GET RESHUFFLE_LIBGCC_FILE PARENT_PATH RESHUFFLE_GCC_INSTALL_DIR)
        list(APPEND RESHUFFLE_CLANG_TIDY_COMMAND "--extra-arg=--gcc-install-dir=${RESHUFFLE_GCC_INSTALL_DIR}")
    endif ()
endif ()

function(reshuffle_enable_warnings target)
    # With GCC, CMake scans C++20 sources for modules by adding GCC-only flags (e.g., -fmodules-ts) that clang-tidy
    # rejects. The project does not use modules, so the scan is turned off
    if (RESHUFFLE_CLANG_TIDY)
        set_target_properties(${target} PROPERTIES
                CXX_CLANG_TIDY "${RESHUFFLE_CLANG_TIDY_COMMAND}"
                CXX_SCAN_FOR_MODULES OFF)
    endif ()

    if (NOT RESHUFFLE_WARNINGS)
        return()
    endif ()

    if (MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else ()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif ()
endfunction()
