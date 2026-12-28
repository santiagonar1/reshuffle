    add_executable(basic_demo.out basic_demo.cpp)
    reshuffle_enable_warnings(basic_demo.out)

    target_link_libraries(basic_demo.out
            PRIVATE reshuffle
            PRIVATE MPI::MPI_CXX
    )