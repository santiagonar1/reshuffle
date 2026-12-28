# COSTA

As explained in [their repository](https://github.com/eth-cscs/COSTA/tree/master):

> COSTA is a communication-optimal, highly-optimised algorithm for data redistribution across multiple processors,
> using MPI and OpenMP and offering the possibility to transpose and scale some or all data.

You can check our [costa_benchmark.cpp](../benchmarks/costa_benchmark.cpp) for an example of how to use it. COSTA is
only needed for this benchmark, which is built with `-DRESHUFFLE_TEST_COSTA=ON`.

## Version and where COSTA comes from

We use exactly COSTA **2.3.3** (set in [cmake/Costa.cmake](../cmake/Costa.cmake)). When configuring, the build system
looks for it in this order:

1. **An installed COSTA 2.3.3**, e.g., one you installed manually (see [below](#manual-installation)). Indicate its
   installation path with `-DCMAKE_PREFIX_PATH`. Installed copies of other versions are ignored.
2. **The COSTA 2.3.3 sources in a local folder**, given with `-DFETCHCONTENT_SOURCE_DIR_COSTA`. COSTA is then built as
   part of this project.
3. **Otherwise, the 2.3.3 release is downloaded from GitHub**, checked against its SHA256 hash, and built as part of
   this project.

Configure prints which one was used, e.g., `COSTA: using installed version 2.3.3 from ...`. Either way, COSTA is not
installed together with reshuffle.

Two standard CMake options are useful here:

- `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` makes sure nothing is downloaded: if COSTA is neither installed nor available
  as local sources, configure stops with an error explaining what to do.
- `-DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=NEVER` ignores any installed COSTA, so the sources are always used (downloaded
  or local).

## Requirements

COSTA needs OpenMP and, for the ScaLAPACK wrapper the benchmark uses, a ScaLAPACK library. When COSTA is built as part
of this project, we use its `CUSTOM` ScaLAPACK backend (change it with `-DCOSTA_SCALAPACK=...`). COSTA finds ScaLAPACK
in the usual system locations, or where the `SCALAPACK_ROOT` environment variable points to. See also our
[ScaLAPACK notes](./scalapack.md).

## Machines without access to GitHub

On a machine that cannot download from GitHub, get the
[COSTA 2.3.3 release archive](https://github.com/eth-cscs/COSTA/archive/refs/tags/v2.3.3.tar.gz) somewhere else and
copy it over. Then either:

- extract it and pass the folder to `cmake`, so that COSTA is built as part of this project:

  ```shell
  tar -xzf COSTA-2.3.3.tar.gz   # creates COSTA-2.3.3/
  cmake -DRESHUFFLE_TEST_COSTA=ON -DFETCHCONTENT_SOURCE_DIR_COSTA=/path/to/COSTA-2.3.3 -DFETCHCONTENT_FULLY_DISCONNECTED=ON ...
  ```

- or install it manually, as described next.

## Manual Installation

See also [their installation instructions](https://github.com/eth-cscs/COSTA/blob/master/INSTALL.md). From the
extracted 2.3.3 sources:

```shell
cd /path/to/COSTA-2.3.3
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCOSTA_SCALAPACK=CUSTOM -DCMAKE_INSTALL_PREFIX=/path/to/costa/installation
cmake --build build --parallel
cmake --install build
```

Then indicate the installation path when configuring this project:

```shell
cmake -DRESHUFFLE_TEST_COSTA=ON -DCMAKE_PREFIX_PATH=/path/to/costa/installation ...
```

### macOS

We assume that you use [Homebrew](https://brew.sh/) and our
[MacBrewLLVMToolchain.cmake](../cmake/MacBrewLLVMToolchain.cmake). Install ScaLAPACK and OpenMP:

```shell
brew install scalapack libomp
```

Homebrew's ScaLAPACK uses Homebrew's OpenBLAS, which links Homebrew's `libomp`. The LLVM toolchain, however, comes with
its own OpenMP runtime, and by default COSTA is compiled against that one. A program that ends up with both runtimes
aborts at startup with `OMP: Error #15: Initializing libomp.dylib, but found libomp.dylib already initialized`. To avoid
this, use Homebrew's `libomp` everywhere by adding these flags when configuring this project, whichever way COSTA comes
from (an installed COSTA looks up OpenMP again in this project), and also when installing COSTA manually:

```shell
-DOpenMP_CXX_FLAGS="-fopenmp=libomp -I/opt/homebrew/opt/libomp/include" \
-DOpenMP_CXX_LIB_NAMES=omp \
-DOpenMP_omp_LIBRARY=/opt/homebrew/opt/libomp/lib/libomp.dylib
```

For example, building COSTA as part of this project:

```shell
cmake -S . -B build \
  -DCMAKE_PROJECT_TOP_LEVEL_INCLUDES=conan_provider.cmake \
  -DCMAKE_TOOLCHAIN_FILE=cmake/MacBrewLLVMToolchain.cmake \
  -DRESHUFFLE_TEST_COSTA=ON \
  -DOpenMP_CXX_FLAGS="-fopenmp=libomp -I/opt/homebrew/opt/libomp/include" \
  -DOpenMP_CXX_LIB_NAMES=omp \
  -DOpenMP_omp_LIBRARY=/opt/homebrew/opt/libomp/lib/libomp.dylib
```
