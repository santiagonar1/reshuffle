# Use Homebrew LLVM toolchain consistently (compiler + archiver + ranlib) on Apple silicon Macs.
set(CMAKE_C_COMPILER "/opt/homebrew/opt/llvm/bin/clang")
set(CMAKE_CXX_COMPILER "/opt/homebrew/opt/llvm/bin/clang++")

# CMake would pick Apple's /usr/bin/ar on macOS (and llvm-ranlib); use LLVM's for both, so archives with LLVM
# bitcode (e.g. LTO) work. Not forced, so -DCMAKE_AR=... / -DCMAKE_RANLIB=... still override them.
set(CMAKE_AR "/opt/homebrew/opt/llvm/bin/llvm-ar" CACHE FILEPATH "Archiver")
set(CMAKE_RANLIB "/opt/homebrew/opt/llvm/bin/llvm-ranlib" CACHE FILEPATH "Ranlib")

# Link against Homebrew's libc++ and libunwind (matching the headers clang++ uses) instead of the system ones, for
# executables and libraries. The _INIT variables are only the initial value of CMAKE_<TYPE>_LINKER_FLAGS: flags from the
# LDFLAGS environment variable are added to them, and -DCMAKE_<TYPE>_LINKER_FLAGS=... replaces them.
set(RESHUFFLE_BREW_LLVM_LINKER_FLAGS "-L/opt/homebrew/opt/llvm/lib/c++ -L/opt/homebrew/opt/llvm/lib/unwind -lunwind")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${RESHUFFLE_BREW_LLVM_LINKER_FLAGS}")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "${RESHUFFLE_BREW_LLVM_LINKER_FLAGS}")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "${RESHUFFLE_BREW_LLVM_LINKER_FLAGS}")
