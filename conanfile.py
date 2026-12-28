from conan import ConanFile


class MyProjectConan(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps"

    # Optional parts of the project, each with its own dependencies. When building with CMake, these are set from the
    # matching RESHUFFLE_* options (see CMakeLists.txt), so that only the dependencies actually needed are fetched. The
    # defaults match those of the CMake options when reshuffle is built on its own.
    options = {
        "with_tests": [True, False],  # RESHUFFLE_BUILD_TESTS
        "with_demos": [True, False],  # RESHUFFLE_BUILD_DEMOS
        "with_benchmarks": [True, False],  # RESHUFFLE_BUILD_BENCHMARKS
        "with_profiling": [True, False],  # RESHUFFLE_PROFILING
    }
    default_options = {
        "with_tests": True,
        "with_demos": True,
        "with_benchmarks": True,
        "with_profiling": False,
    }

    def requirements(self):
        # Needed by the library itself
        self.requires("zpp_bits/4.4.25")

        if self.options.with_tests:
            self.requires("gtest/1.17.0")
        if self.options.with_demos:
            self.requires("abseil/20260107.1")
        if self.options.with_benchmarks:
            self.requires("benchmark/1.9.5")
        if self.options.with_profiling:
            self.requires("tracy/0.13.1")

    def configure(self):
        if self.options.with_tests:
            self.options["gtest/*"].build_gmock = True
