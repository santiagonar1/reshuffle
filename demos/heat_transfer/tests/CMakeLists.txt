find_package(GTest REQUIRED)
include(GoogleTest)

function(register_test TEST_NAME)
    # create an executable in which the tests will be stored
    add_executable(${TEST_NAME} ${ARGN})
    reshuffle_enable_warnings(${TEST_NAME})

    # link the Google test infrastructure, mocking library, and a default main function to
    # the test executable.  Remove g_test_main if writing your own main function.
    target_link_libraries(${TEST_NAME}
            PRIVATE GTest::gtest
            PRIVATE GTest::gmock
            PRIVATE GTest::gtest_main
            PRIVATE ${LIBRARY_NAME}
    )

    target_compile_definitions(${TEST_NAME} PRIVATE RESHUFFLE_TESTING)


    # gtest_discover_tests replaces gtest_add_tests,
    # see https://cmake.org/cmake/help/v3.10/module/GoogleTest.html for more options to pass to it
    gtest_discover_tests(${TEST_NAME}
            PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    )
    set_target_properties(${TEST_NAME} PROPERTIES FOLDER tests)
endfunction()

file(GLOB SOURCES CONFIGURE_DEPENDS
        *.cpp
)

register_test(${LIBRARY_NAME}_tests
        ${SOURCES}
)

# End-to-end check of the demo: the temperature field must not depend on the number of ranks. Runs the demo with 1, 4
# and 6 ranks and compares the output (see check_rank_independence.cmake). With an adaptation every 2 of the 12
# iterations, the 6-rank run grows from 1 to 6 ranks, and the 4-rank run grows from 1 to 4 and then shrinks to 1 and 2,
# so this exercises the halo exchange and every redistribution done by reshuffle.
find_package(MPI REQUIRED MODULE)
include(MpiexecFlags)

set(heat_transfer_rank_counts 4 6)
# Lists are passed |-separated: add_test would otherwise split them into separate arguments
list(JOIN heat_transfer_rank_counts "|" heat_transfer_rank_counts_arg)
list(JOIN MPIEXEC_PREFLAGS "|" heat_transfer_preflags)
list(APPEND heat_transfer_preflags ${RESHUFFLE_MPIEXEC_OVERSUBSCRIBE_FLAGS})
list(JOIN heat_transfer_preflags "|" heat_transfer_preflags)
list(JOIN MPIEXEC_POSTFLAGS "|" heat_transfer_postflags)

add_test(NAME ${LIBRARY_NAME}_rank_independence
        COMMAND ${CMAKE_COMMAND}
        -DDEMO=$<TARGET_FILE:${LIBRARY_NAME}.out>
        -DMPIEXEC=${MPIEXEC_EXECUTABLE}
        -DNUMPROC_FLAG=${MPIEXEC_NUMPROC_FLAG}
        "-DPREFLAGS=${heat_transfer_preflags}"
        "-DPOSTFLAGS=${heat_transfer_postflags}"
        "-DDEMO_ARGS=--num_iterations=12|--adaptation_frequency=2|--num_rows=24|--num_columns=30"
        "-DRANK_COUNTS=${heat_transfer_rank_counts_arg}"
        -DOUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/rank_independence_output
        -P ${CMAKE_CURRENT_SOURCE_DIR}/check_rank_independence.cmake
)
# It starts mpiexec three times, which can take longer than the 5 s per test of the test presets on a CI runner. Up to
# 6 ranks run at once
set_tests_properties(${LIBRARY_NAME}_rank_independence PROPERTIES
        TIMEOUT 60
        PROCESSORS 6
)
