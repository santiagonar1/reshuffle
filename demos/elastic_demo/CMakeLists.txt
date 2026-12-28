    add_executable(elastic_demo.out elastic_demo.cpp)
    reshuffle_enable_warnings(elastic_demo.out)

    target_link_libraries(elastic_demo.out
            PRIVATE reshuffle
            PRIVATE MPI::MPI_CXX
    )