cmake_minimum_required(VERSION 3.26)
project(reshuffle VERSION 0.0.1)

# Check for minimum GCC version
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    if (CMAKE_CXX_COMPILER_VERSION VERSION_LESS 14)
        message(FATAL_ERROR "GCC version must be at least 14. Detected version is ${CMAKE_CXX_COMPILER_VERSION}")
    endif ()
endif ()

set(namespace "${PROJECT_NAME}")

# Defines CMAKE_INSTALL_INCLUDEDIR, CMAKE_INSTALL_LIBDIR, ... Must come before they are used, e.g., in the
# target_include_directories of the library below
include(GNUInstallDirs)

# Where to find our CMake modules. Needs to be called before any add_subdirectory for them to have access to the variable
set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif ()

# Give Debug libraries a different file name (e.g., libreshuffle_debug.a), so that Debug and Release builds can be
# installed side by side in the same prefix without overwriting each other
if (NOT DEFINED CMAKE_DEBUG_POSTFIX)
    set(CMAKE_DEBUG_POSTFIX _debug)
endif ()

find_package(MPI REQUIRED MODULE)
find_package(zpp_bits REQUIRED)

message(STATUS "Found MPI_CXX_COMPILER: ${MPI_CXX_COMPILER}")

option(RESHUFFLE_BUILD_TESTS "Build tests" ON)
option(RESHUFFLE_BUILD_DEMOS "Build demos" ON)
option(RESHUFFLE_BUILD_BENCHMARKS "Build benchmarks" ON)
# Tests, demos, benchmarks and install rules default to ON only when reshuffle is built on its own, and to OFF when it is
# part of another project (e.g., via add_subdirectory or FetchContent)
option(RESHUFFLE_BUILD_TESTS "Build tests" ${PROJECT_IS_TOP_LEVEL})
option(RESHUFFLE_BUILD_DEMOS "Build demos" ${PROJECT_IS_TOP_LEVEL})
option(RESHUFFLE_BUILD_BENCHMARKS "Build benchmarks" ${PROJECT_IS_TOP_LEVEL})
option(RESHUFFLE_BUILD_DYN_PROC_DEMO "Turn on compilation Dyn Proc Demo. Requires special OpenMPI" OFF)
option(RESHUFFLE_TEST_SCALAPACK "Build examples and benchmarks of ScaLAPACK" OFF)
option(RESHUFFLE_TEST_COSTA "Build examples and benchmarks of the COSTA library" OFF)
option(RESHUFFLE_PROFILING "Turns profiling on" OFF)

if (RESHUFFLE_TEST_SCALAPACK)
    include(FindScalapackPackages)
endif ()

if (RESHUFFLE_TEST_COSTA)
    find_package(costa REQUIRED)
endif ()

if (RESHUFFLE_PROFILING)
    message(STATUS "Profiling is enabled - Tracy profiler will be used")
    find_package(Tracy REQUIRED)
endif ()


enable_testing()

file(GLOB SOURCES
        src/*.cpp
)

file(GLOB MY_PUBLIC_HEADERS
        include/reshuffle/*.hpp
)

add_library(${PROJECT_NAME})
add_library(${namespace}::${PROJECT_NAME} ALIAS ${PROJECT_NAME})

target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_23)

target_sources(${PROJECT_NAME}
        PRIVATE ${SOURCES}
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

# See: https://decovar.dev/blog/2021/03/08/cmake-cpp-library/#include-directories
target_include_directories(${PROJECT_NAME}
        PRIVATE
        # where the library itself will look for its internal headers
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        PUBLIC
        # where top-level project will look for the library's public headers
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        # where external projects will look for the library's public headers
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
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


include(Install)