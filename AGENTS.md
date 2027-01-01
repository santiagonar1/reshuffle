# AGENTS.md

reshuffle is a C++23 library that redistributes distributed data between MPI ranks. Requirements, setup and build
options are in the [README](README.md).

## Build and test

Use the CMake presets (`mac-llvm-*`, `linux-gcc-*`, `linux-clang-*`; `-debug` or `-release`):

```sh
cmake --preset mac-llvm-release
cmake --build build/mac-llvm-release
ctest --preset mac-llvm-release
```

- Always run the tests with the test preset: it sets the 5 s timeout that CI uses, so an MPI deadlock fails
  instead of hanging.
- Serial tests are in `tests/serial_tests`, MPI tests in `tests/mpi_tests`, benchmarks in `benchmarks`.

## Before saying a change is done

Run everything CI runs, not only the tests:

- **clang-format**: `clang-format --dry-run --Werror <changed files>`.
- **clang-tidy**: configure with `-DRESHUFFLE_CLANG_TIDY=ON -DCMAKE_COMPILE_WARNING_AS_ERROR=ON` and build; warnings
  are errors.
- **cppcheck**, with the exact CI flags:

  ```sh
  cppcheck --enable=warning,style,performance,portability --std=c++20 --inconclusive --inline-suppr \
      --suppress=funcArgNamesDifferent --error-exitcode=1 benchmarks demos include src tests
  ```

When a finding is intentional, write a comment with the reason, then `// cppcheck-suppress <id>` on the line before
and `// NOLINT(<check>)` inline if clang-tidy also flags it (see `tests/serial_tests/mpi_handle_test.cpp`).

## Conventions

- New fallible functions return `std::expected` instead of throwing: the code is moving from exceptions to
  Rust-like results.
- Tests check behavior, and a test for a fix should fail without the fix. For performance changes, compare
  benchmarks against a build without the change.
- Only commit or push when asked.
