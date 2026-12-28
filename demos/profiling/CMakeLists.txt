    add_executable(profiling.out profiling.cpp)
    reshuffle_enable_warnings(profiling.out)

    target_link_libraries(profiling.out
            PRIVATE reshuffle
            PRIVATE MPI::MPI_CXX
    )