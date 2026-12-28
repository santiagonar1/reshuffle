set(LIBRARY_NAME "heat_transfer")

set(SOURCES
        src/grid_operations.cpp
        src/processor_info.cpp
        src/vtk_writer.cpp
)

add_library(${LIBRARY_NAME}
        ${SOURCES}
)
reshuffle_enable_warnings(${LIBRARY_NAME})

target_link_libraries(${LIBRARY_NAME}
        PUBLIC reshuffle
)

target_include_directories(${LIBRARY_NAME}
        PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(${LIBRARY_NAME}
        PUBLIC cxx_std_23
)

if (RESHUFFLE_BUILD_TESTS)
    add_subdirectory(tests)
endif ()
add_subdirectory(app)
