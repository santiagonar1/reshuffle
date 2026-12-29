find_package(benchmark REQUIRED)

function(compile_benchmark benchmark_name)
    add_executable(${benchmark_name}.out ${benchmark_name}.cpp)
    reshuffle_enable_warnings(${benchmark_name}.out)
    target_link_libraries(${benchmark_name}.out
            PRIVATE reshuffle
            PRIVATE benchmark::benchmark
    )
    # tests/common/include holds test data types shared with the MPI tests (e.g. autopas_particle.hpp)
    target_include_directories(${benchmark_name}.out
            PRIVATE include
            PRIVATE ${PROJECT_SOURCE_DIR}/tests/common/include
    )
endfunction()

compile_benchmark(reshuffle_benchmark)
compile_benchmark(strategy_benchmark)
compile_benchmark(reshuffle_reordering_benchmark)

if (RESHUFFLE_TEST_SCALAPACK)
    add_executable(scalapack_benchmark.out scalapack_benchmark.cpp)
    reshuffle_enable_warnings(scalapack_benchmark.out)
    target_link_libraries(scalapack_benchmark.out
            PRIVATE MPI::MPI_CXX
            PRIVATE ScalapackLibrary
            PRIVATE benchmark::benchmark
    )
    target_include_directories(scalapack_benchmark.out
            PRIVATE include
    )
endif ()

if (RESHUFFLE_TEST_COSTA)
    add_executable(costa_benchmark.out costa_benchmark.cpp)
    reshuffle_enable_warnings(costa_benchmark.out)
    target_link_libraries(costa_benchmark.out
            PRIVATE MPI::MPI_CXX
            PRIVATE costa::costa_scalapack
            PRIVATE costa::costa
            PRIVATE benchmark::benchmark
    )
    target_include_directories(costa_benchmark.out
            PRIVATE include
    )
endif ()