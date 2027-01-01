cmake_minimum_required(VERSION 3.28)
project(reshuffle VERSION 0.0.1)

# Minimum compiler versions. Keep in sync with the requirements in the README
set(RESHUFFLE_MIN_GCC_VERSION 15)
set(RESHUFFLE_MIN_CLANG_VERSION 21)
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS RESHUFFLE_MIN_GCC_VERSION)
    message(FATAL_ERROR
            "GCC version must be at least ${RESHUFFLE_MIN_GCC_VERSION}. Detected version is ${CMAKE_CXX_COMPILER_VERSION}")
elseif (CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS RESHUFFLE_MIN_CLANG_VERSION)
    message(FATAL_ERROR
            "Clang version must be at least ${RESHUFFLE_MIN_CLANG_VERSION}. Detected version is ${CMAKE_CXX_COMPILER_VERSION}")
endif ()

set(namespace "${PROJECT_NAME}")

# Defines CMAKE_INSTALL_INCLUDEDIR, CMAKE_INSTALL_LIBDIR, ... Included early so that they are available everywhere
include(GNUInstallDirs)

# Where to find our CMake modules. Needs to be called before any add_subdirectory for them to have access to the variable.
# Prepended, not set, to keep any module paths given by the user, a toolchain or a parent project, while making sure
# that our modules (e.g., Install.cmake) take precedence over others with the same name
list(PREPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# Default to a Release build, stored in the cache so that it is visible (e.g., in IDEs or with cmake -L). Only when
# reshuffle is built on its own with a single-config generator (e.g., Ninja or Makefiles): multi-config generators
# (e.g., Xcode or Ninja Multi-Config) choose the configuration at build time, and as part of another project the build
# type is that project's choice
get_property(RESHUFFLE_IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if (PROJECT_IS_TOP_LEVEL AND NOT RESHUFFLE_IS_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
    message(STATUS "No build type given, defaulting to Release")
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif ()

# Give Debug libraries a different file name (e.g., libreshuffle_debug.a), so that Debug and Release builds can be
# installed side by side in the same prefix without overwriting each other
if (NOT DEFINED CMAKE_DEBUG_POSTFIX)
    set(CMAKE_DEBUG_POSTFIX _debug)
endif ()

# Tests, demos, benchmarks and install rules default to ON only when reshuffle is built on its own, and to OFF when it is
# part of another project (e.g., via add_subdirectory or FetchContent)
option(RESHUFFLE_BUILD_TESTS "Build tests" ${PROJECT_IS_TOP_LEVEL})
option(RESHUFFLE_BUILD_DEMOS "Build demos" ${PROJECT_IS_TOP_LEVEL})
option(RESHUFFLE_BUILD_BENCHMARKS "Build benchmarks" ${PROJECT_IS_TOP_LEVEL})
option(RESHUFFLE_INSTALL "Generate install rules for reshuffle" ${PROJECT_IS_TOP_LEVEL})
option(RESHUFFLE_WARNINGS "Enable compiler warnings (-Wall -Wextra -Wpedantic) on reshuffle's own targets" ${PROJECT_IS_TOP_LEVEL})
option(RESHUFFLE_CLANG_TIDY "Run clang-tidy (with the repository's .clang-tidy) while compiling reshuffle's own targets" OFF)
option(RESHUFFLE_BUILD_DYN_PROC_DEMO "Turn on compilation Dyn Proc Demo. Requires special OpenMPI" OFF)
option(RESHUFFLE_TEST_SCALAPACK "Build examples and benchmarks of ScaLAPACK" OFF)
option(RESHUFFLE_TEST_COSTA "Build examples and benchmarks of the COSTA library" OFF)
option(RESHUFFLE_PROFILING "Turns profiling on" OFF)

# Tell Conan which optional dependencies are needed, so that it only fetches those (see the options in conanfile.py).
# conan_provider.cmake runs `conan install` at the first find_package() below, passing CONAN_INSTALL_ARGS along. Only
# when reshuffle is built on its own: as part of another project, conan install is that project's, with its own
# conanfile
function(reshuffle_add_conan_option conan_option cmake_option)
    if (${cmake_option})
        list(APPEND CONAN_INSTALL_ARGS "--options=&:${conan_option}=True")
    else ()
        list(APPEND CONAN_INSTALL_ARGS "--options=&:${conan_option}=False")
    endif ()
    set(CONAN_INSTALL_ARGS "${CONAN_INSTALL_ARGS}" PARENT_SCOPE)
endfunction()

if (PROJECT_IS_TOP_LEVEL)
    reshuffle_add_conan_option(with_tests RESHUFFLE_BUILD_TESTS)
    reshuffle_add_conan_option(with_demos RESHUFFLE_BUILD_DEMOS)
    reshuffle_add_conan_option(with_benchmarks RESHUFFLE_BUILD_BENCHMARKS)
    reshuffle_add_conan_option(with_profiling RESHUFFLE_PROFILING)
endif ()

find_package(MPI REQUIRED MODULE)
include(MpiLtoFlags)
find_package(zpp_bits REQUIRED)

message(STATUS "Found MPI_CXX_COMPILER: ${MPI_CXX_COMPILER}")

include(CompilerWarnings)

if (RESHUFFLE_TEST_SCALAPACK)
    include(FindScalapackPackages)
endif ()

if (RESHUFFLE_TEST_COSTA)
    include(Costa)
endif ()

if (RESHUFFLE_PROFILING)
    message(STATUS "Profiling is enabled - Tracy profiler will be used")
    find_package(Tracy REQUIRED)
endif ()


enable_testing()

file(GLOB SOURCES CONFIGURE_DEPENDS
        src/*.cpp
)

file(GLOB PUBLIC_HEADERS CONFIGURE_DEPENDS
        include/reshuffle/*.hpp
)

add_library(${PROJECT_NAME})
add_library(${namespace}::${PROJECT_NAME} ALIAS ${PROJECT_NAME})
reshuffle_enable_warnings(${PROJECT_NAME})

target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_23)

# The public headers form a file set: BASE_DIRS puts include/ on the include path of the library and its users (in the
# build tree and, once installed, in the install tree), and install(TARGETS ... FILE_SET HEADERS) installs them keeping
# their layout relative to it, i.e., <prefix>/include/reshuffle/*.hpp
target_sources(${PROJECT_NAME}
        PRIVATE ${SOURCES}
        PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include
        FILES ${PUBLIC_HEADERS}
)

target_link_libraries(${PROJECT_NAME}
        PUBLIC MPI::MPI_CXX
        PUBLIC zpp_bits::zpp_bits
)

if (RESHUFFLE_PROFILING)
    target_compile_definitions(${PROJECT_NAME} PUBLIC ENABLE_PROFILING_RESHUFFLE)
    target_link_libraries(${PROJECT_NAME}
            PUBLIC Tracy::TracyClient)
endif ()

# The public include directory comes from the HEADERS file set above
target_include_directories(${PROJECT_NAME}
        PRIVATE
        # where the library itself will look for its internal headers
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if (RESHUFFLE_BUILD_DEMOS)
    message(STATUS "Demos will be compiled")
    add_subdirectory(demos)
else ()
    message(STATUS "Demos will NOT be compiled")
endif ()

if (RESHUFFLE_BUILD_TESTS)
    message(STATUS "Tests will be compiled")
    add_subdirectory(tests)
else ()
    message(STATUS "Tests will NOT be compiled")
endif ()

if (RESHUFFLE_BUILD_BENCHMARKS)
    message(STATUS "Benchmarks will be compiled")
    add_subdirectory(benchmarks)
else ()
    message(STATUS "Benchmarks will NOT be compiled")
endif ()


if (RESHUFFLE_INSTALL)
    include(Install)
endif ()
