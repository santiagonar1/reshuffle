# Removes the link-time optimization flags that an MPI compiler wrapper passes on to MPI::MPI_CXX.
#
# Some packaged MPI builds leak the flags they were built with into their wrappers: e.g., MPICH on Ubuntu adds
# `-flto=auto -ffat-lto-objects`, and FindMPI copies them into the interface of MPI::MPI_CXX, so that every object that
# links MPI is built with LTO. With Clang, the objects then carry LLVM bitcode, which GNU ld reads through the LLVM gold
# plugin in /usr/lib/bfd-plugins. If that plugin comes from an older LLVM than the compiler (e.g., Clang 21 with the
# plugin of LLVM 20), it fails ("LLVM gold plugin has failed to create LTO module: Invalid record") and the link finds
# none of the symbols of those objects. How the project is optimized is up to its build, not to how MPI was packaged.
include_guard(GLOBAL)

if (TARGET MPI::MPI_CXX)
    foreach (property IN ITEMS INTERFACE_COMPILE_OPTIONS INTERFACE_LINK_OPTIONS)
        get_target_property(options MPI::MPI_CXX ${property})
        if (NOT options)
            continue()
        endif ()
        set(kept_options "${options}")
        # -flto, -flto=<...>, -fno-lto, -ffat-lto-objects and -fno-fat-lto-objects, also inside generator expressions
        list(FILTER kept_options EXCLUDE REGEX "-f(no-)?(fat-)?lto")
        if (NOT kept_options STREQUAL options)
            message(STATUS "Removing LTO flags that MPI adds to ${property} of MPI::MPI_CXX: ${options}")
            set_target_properties(MPI::MPI_CXX PROPERTIES ${property} "${kept_options}")
        endif ()
    endforeach ()
endif ()
