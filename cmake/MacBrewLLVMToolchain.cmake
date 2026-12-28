# Use Homebrew LLVM toolchain consistently (compiler + archiver + ranlib).
set(CMAKE_C_COMPILER "/opt/homebrew/opt/llvm/bin/clang" CACHE FILEPATH "" FORCE)
set(CMAKE_CXX_COMPILER "/opt/homebrew/opt/llvm/bin/clang++" CACHE FILEPATH "" FORCE)

set(CMAKE_AR "/opt/homebrew/opt/llvm/bin/llvm-ar" CACHE FILEPATH "" FORCE)
set(CMAKE_RANLIB "/opt/homebrew/opt/llvm/bin/llvm-ranlib" CACHE FILEPATH "" FORCE)

# Link against Homebrew's libc++ and libunwind (matching the headers clang++ uses) instead of the system ones, for
# executables and libraries. The _INIT variables are only the initial value of CMAKE_<TYPE>_LINKER_FLAGS: flags from the
# LDFLAGS environment variable are added to them, and -DCMAKE_<TYPE>_LINKER_FLAGS=... replaces them.
set(RESHUFFLE_BREW_LLVM_LINKER_FLAGS "-L/opt/homebrew/opt/llvm/lib/c++ -L/opt/homebrew/opt/llvm/lib/unwind -lunwind")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${RESHUFFLE_BREW_LLVM_LINKER_FLAGS}")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "${RESHUFFLE_BREW_LLVM_LINKER_FLAGS}")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "${RESHUFFLE_BREW_LLVM_LINKER_FLAGS}")

# Optional: ensure the target arch is consistent with your link line.
set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "" FORCE)
