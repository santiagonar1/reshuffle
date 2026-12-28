    add_executable(scalapack_demo.out scalapack_demo.cpp)
    reshuffle_enable_warnings(scalapack_demo.out)
    target_link_libraries(scalapack_demo.out
            PRIVATE MPI::MPI_CXX
            PRIVATE ScalapackLibrary
    )