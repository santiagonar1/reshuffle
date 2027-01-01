find_package(GTest REQUIRED)
include(GoogleTest)

function(reshuffle_register_test TEST_NAME)
    # create an executable in which the tests will be stored
    add_executable(${TEST_NAME} ${ARGN})
    reshuffle_enable_warnings(${TEST_NAME})

    target_include_directories(${TEST_NAME}
            PRIVATE include
            PRIVATE ${PROJECT_SOURCE_DIR}/tests/common/include
    )

    # link the Google test infrastructure, mocking library, and a default main function to
    # the test executable.  Remove g_test_main if writing your own main function.
    target_link_libraries(${TEST_NAME}
            PRIVATE GTest::gtest
            PRIVATE GTest::gmock
            PRIVATE GTest::gtest_main
            PRIVATE reshuffle)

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

reshuffle_register_test(reshuffle_tests
        ${SOURCES})