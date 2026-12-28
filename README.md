# Reshuffle

A simple MPI library to redistribute data among ranks. The initial goal is to support data redistribution in elastic
applications, where the number of ranks might change at runtime.

**NOTE**: Keep in mind that the library is currently under development, and thus the API is not yet stable. This also
means that we still need to improve the performance of the library.

[TOC]

## Build and Install

If you are trying to do more complicated things, like building the library with different compilers in the same
machine, please take a look at [compiling rehsuffle](./docs/compiling_reshuffle.md).

### Requirements

We like to use bleeding edge compilers, as they are more likely to catch bugs and allows us to experiment with new
features of the language:

- Clang-21/gcc-15 or newer.
- [Conan 2](https://docs.conan.io/2/installation.html).
- [Ninja](https://ninja-build.org/) (if you use our CMake presets).
- ScaLAPACK (if you want to compile the benchmark).
- [COSTA](https://github.com/eth-cscs/COSTA) 2.3.3 (if you want to compile its benchmark). It is downloaded
  automatically, or see [COSTA](./docs/costa.md) to use a local copy.

### Build

#### With CMake presets

The easiest way is to use our [CMake presets](CMakePresets.json), which take care of the compiler, of installing the
dependencies with Conan, and of the build type. To configure, build and run the tests in one go:

```shell
cmake --workflow --preset mac-llvm-debug
```

Each preset uses its own build folder, `build/<preset>`. The available presets (only those for your platform are
listed by `cmake --list-presets`) are:

| Preset                                       | Platform and compiler                   |
|----------------------------------------------|-----------------------------------------|
| `mac-llvm-debug`, `mac-llvm-release`         | macOS, Homebrew's LLVM (see below)      |
| `linux-gcc-debug`, `linux-gcc-release`       | Linux, GCC                              |
| `linux-clang-debug`, `linux-clang-release`   | Linux, Clang with libc++                |
| `mac-llvm-install`, `linux-gcc-install`, ... | Library only, to install it (see below) |

You can also run the steps separately, e.g., `cmake --preset mac-llvm-debug`, then
`cmake --build --preset mac-llvm-debug`, and `ctest --preset mac-llvm-debug`. IDEs like CLion and VS Code pick up the
presets automatically.

For settings that only apply to your machine (e.g., the location of MPI or of [COSTA](./docs/costa.md)), create a
`CMakeUserPresets.json` next to `CMakePresets.json`. It is ignored by git, and its presets can extend ours:

```json
{
  "version": 6,
  "configurePresets": [
    {
      "name": "my-debug",
      "inherits": "mac-llvm-debug",
      "cacheVariables": {
        "RESHUFFLE_TEST_COSTA": "ON",
        "CMAKE_PREFIX_PATH": "/path/to/costa/installation"
      }
    }
  ]
}
```

#### Without presets

We use [conan](https://conan.io/) as package manager. Thus, in order to correctly install all the dependencies
required by the library, you need to specify a `conan_provider.cmake` file. We include one in our project, so
the following lines should be enough to compile the library and its examples.

```shell
mkdir build && cd build
cmake -DCMAKE_PROJECT_TOP_LEVEL_INCLUDES=conan_provider.cmake ..
make
```

If `cmake` fails to detect the location of your MPI library, use instead:

```sh
cmake -DCMAKE_PROJECT_TOP_LEVEL_INCLUDES=conan_provider.cmake -DCMAKE_CXX_COMPILER:FILEPATH=/path/to/mpicxx -DCMAKE_C_COMPILER:FILEPATH=/path/to/mpicc ..
```

There are additional options to, for example, disable the compilation of the test files. Check those directly in the
cmake configuration.

If you happen to use MacOS, we highly recommend using [Homebrew](https://brew.sh/) to install Clang. If you do so,
use the [MacBrewLLVMToolchain](cmake/MacBrewLLVMToolchain.cmake) to configure your environment:

```shell
mkdir build && cd build
cmake -DCMAKE_PROJECT_TOP_LEVEL_INCLUDES=conan_provider.cmake -DCMAKE_TOOLCHAIN_FILE=cmake/MacBrewLLVMToolchain.cmake ..
make
```

### Install / Use in external projects

The previous steps are enough to play with the demos and check that dependencies of the library are satisfied. But If
you want to use `reshuffle` with an external project, you will need to install it. If your project is a CMake project,
we suggest you take a look at our [Simple reshuffle app](https://github.com/santiagonar1/simple-reshuffle-app) project,
where we showcase how to easily install `reshuffle` in an external project.

The easiest way to install the library is with the `*-install` CMake presets (`mac-llvm-install`,
`linux-gcc-install` and `linux-clang-install`). They build only the library, in Release, and install it in the
`install` folder of this repository:

```shell
cmake --workflow --preset mac-llvm-install
```

Any setting of the preset can be overridden when configuring. For example, to install somewhere else:

```shell
cmake --preset mac-llvm-install -DCMAKE_INSTALL_PREFIX=/path/to/install
cmake --build --preset mac-llvm-install
```

The same works for the compilers (`-DCMAKE_C_COMPILER=...` and `-DCMAKE_CXX_COMPILER=...`, e.g., your MPI
wrappers). To also install a Debug build, configure it in a different folder with `-B` and install it in the same
prefix; the Debug library is installed as `libreshuffle_debug.a` next to the Release one, and CMake projects pick
the one matching their build type:

```shell
cmake --preset mac-llvm-install -B build/mac-llvm-install-debug -DCMAKE_BUILD_TYPE=Debug -DCMAKE_INSTALL_PREFIX=/path/to/install
cmake --build build/mac-llvm-install-debug --target install
```

If you install often with the same settings, put them in a preset of your own in `CMakeUserPresets.json` (see
[Build](#build)).

You can also install `reshuffle` without presets. For this, use the `-DCMAKE_INSTALL_PREFIX` at configuration time to
indicate where to install the library, and `-DRESHUFFLE_BUILD_TESTS=OFF -DRESHUFFLE_BUILD_DEMOS=OFF
-DRESHUFFLE_BUILD_BENCHMARKS=OFF` to build only the library. After this, simply run `cmake --build . --target install`.

### Docker

You can use the `Dockerfile` provided by us to create an image in which to build and run the code. So first, build
the image:

```shell
docker build -t reshuffle .
```

Then you can start it and compile/run the code. Note that since the image uses OpenMPI, we need to allow the execution
of MPI code as root in order to successfully compile the tests. This is done with the `--allow-run-as-root`, set via
the `MPIEXEC_PREFLAGS` variable.

```shell
docker run --rm -it -v .:/reshuffle reshuffle bash
mkdir /reshuffle/build && cd /reshuffle/build
cmake -DCMAKE_PROJECT_TOP_LEVEL_INCLUDES=conan_provider.cmake -DMPIEXEC_PREFLAGS=--allow-run-as-root ..
make
```

## Usage

The easiest way to start using the library, is to take a look at our [demos](./demos) folder. You can also take a look
at our large collection of [tests](./tests) in case you want a more in-depth look at the library and its internals.
