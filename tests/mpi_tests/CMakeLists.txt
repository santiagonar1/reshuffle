find_package(GTest REQUIRED)
find_package(MPI REQUIRED MODULE)

include(GoogleTest)

# mpiexec flags that allow starting more ranks than there are cores, e.g., the 6-rank test on a 4-core CI runner. Only
# Open MPI needs them (it refuses to oversubscribe by default); MPICH-based implementations oversubscribe by default.
# Open MPI is detected at compile time, from the OPEN_MPI macro its mpi.h defines (parsing `mpiexec --version` is not
# reliable: some packaged builds print an error instead of the version).
# Override with -DRESHUFFLE_MPIEXEC_OVERSUBSCRIBE_FLAGS="<flags>" (a ;-separated list), or set it empty for no flags
if (NOT DEFINED RESHUFFLE_MPIEXEC_OVERSUBSCRIBE_FLAGS)
    include(CheckCXXSourceCompiles)
    include(CMakePushCheckState)
    cmake_push_check_state(RESET)
    set(CMAKE_REQUIRED_LIBRARIES MPI::MPI_CXX)
    set(CMAKE_REQUIRED_QUIET ON)
    check_cxx_source_compiles([[
        #include <mpi.h>
        #ifndef OPEN_MPI
        #error "not Open MPI"
        #endif
        int main() { return 0; }
    ]] RESHUFFLE_MPI_IS_OPEN_MPI)
    cmake_pop_check_state()
    if (RESHUFFLE_MPI_IS_OPEN_MPI)
        message(STATUS "MPI tests: Open MPI detected (from mpi.h)")
        set(reshuffle_oversubscribe_default "--map-by;:OVERSUBSCRIBE")
    else ()
        message(STATUS "MPI tests: not Open MPI (from mpi.h)")
        set(reshuffle_oversubscribe_default "")
    endif ()
    set(RESHUFFLE_MPIEXEC_OVERSUBSCRIBE_FLAGS "${reshuffle_oversubscribe_default}" CACHE STRING
            "mpiexec flags that allow more ranks than cores in the MPI tests (default: detected for Open MPI)")
endif ()
message(STATUS "MPI tests: oversubscribe flags for mpiexec: '${RESHUFFLE_MPIEXEC_OVERSUBSCRIBE_FLAGS}'")

function(reshuffle_register_mpi_test TEST_BASENAME NUM_CORES)
    set(TEST_NAME "${TEST_BASENAME}.${NUM_CORES}cores")
    # create an executable in which the tests will be stored
    add_executable(${TEST_NAME} ${ARGN} main.cpp)
    reshuffle_enable_warnings(${TEST_NAME})

    target_include_directories(${TEST_NAME}
            PRIVATE include
    )

    # link the Google test infrastructure, mocking library, and a default main function to
    # the test executable.  Remove g_test_main if writing your own main function.
    target_link_libraries(${TEST_NAME}
            reshuffle
            GTest::gmock
            GTest::gtest
    )

    set(MPI_LAUNCHER_COMMAND
            ${MPIEXEC_EXECUTABLE} ${MPIEXEC_NUMPROC_FLAG} ${NUM_CORES} ${MPIEXEC_PREFLAGS}
            ${RESHUFFLE_MPIEXEC_OVERSUBSCRIBE_FLAGS}
    )

    # Fix taken from: https://gist.github.com/scivision/27a35a3ae69ea59959ac0693447d0764
    if (CMAKE_VERSION VERSION_GREATER_EQUAL 3.29)
        set_property(TARGET ${TEST_NAME} PROPERTY TEST_LAUNCHER ${MPI_LAUNCHER_COMMAND})
    else ()
        set_property(TARGET ${TEST_NAME} PROPERTY CROSSCOMPILING_EMULATOR ${MPI_LAUNCHER_COMMAND})
    endif ()

    # gtest_discover_tests replaces gtest_add_tests,
    # see https://cmake.org/cmake/help/v3.10/module/GoogleTest.html for more options to pass to it
    gtest_discover_tests(${TEST_NAME}
            PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    )
    set_target_properties(${TEST_NAME} PROPERTIES FOLDER mpi_tests)
endfunction()

reshuffle_register_mpi_test(reshuffle_mpi_tests 2
        dummy_mpi_test.cpp
        context_test.cpp
        inter_communicator_test.cpp
        mpi_utils_test.cpp
        shuffle_test.cpp
        rank_information_test.cpp
        malleability_simulator_test.cpp
)
reshuffle_register_mpi_test(reshuffle_reorder_test 6
        reorder_test.cpp
)