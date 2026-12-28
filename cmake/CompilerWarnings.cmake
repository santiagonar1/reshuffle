# Compiler warnings for reshuffle's own targets (library, tests, demos and benchmarks), controlled by RESHUFFLE_WARNINGS.
#
# Warnings are added per target as PRIVATE compile options: they apply only when compiling that target's own sources,
# never propagate to users of the library, and do not affect third-party code built as part of the project (e.g.,
# COSTA). Headers of imported dependencies (e.g., from Conan) are included as system headers, so their warnings are
# not reported either.
function(reshuffle_enable_warnings target)
    if (NOT RESHUFFLE_WARNINGS)
        return()
    endif ()

    if (MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else ()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif ()
endfunction()
