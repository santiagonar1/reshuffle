#include <algorithm>
#include <array>
#include <benchmark/benchmark.h>
#include <chrono>
#include <cmath>
#include <functional>
#include <mpi.h>

#include <reshuffle/block_cyclic.hpp>
#include <reshuffle/block_wise.hpp>
#include <reshuffle/reshuffle.hpp>

#include "autopas_particle.hpp"
#include "null_reporter.hpp"
#include "trivially_copyable_data.hpp"

using namespace reshuffle;
using namespace reshuffle::distribution;

using SendType = double;
// Needs serialization: it is not trivially copyable (it has virtual functions)
using SerializationType = MoleculeLJ;
// The same data, but trivially copyable: its bytes are sent as they are
using TriviallyCopyableType = TriviallyCopyableParticle;

template<typename T>
double time_shuffle(const std::vector<T> &local_values, const Context<1> &initial_context,
                    const Context<1> &final_context) {
    // Do the work and time it on each proc
    const auto start = std::chrono::high_resolution_clock::now();
    const auto _ = shuffle(std::mdspan{local_values.data(), local_values.size()}, initial_context,
                           final_context);
    const auto end = std::chrono::high_resolution_clock::now();

    // Now get the max time across all procs:
    // for better or for worse, the slowest processor is the one that is
    // holding back the others in the benchmark.
    const auto duration = std::chrono::duration_cast<std::chrono::duration<double>>(end - start);
    const auto elapsed_seconds = duration.count();

    double max_elapsed_second{};
    MPI_Allreduce(&elapsed_seconds, &max_elapsed_second, 1, MPI_DOUBLE, MPI_MAX, MPI_COMM_WORLD);

    return max_elapsed_second;
}

template<typename T>
double time_scatter(std::vector<T> &local_values, const std::map<RankId, int> &values_per_rank) {
    // Do the work and time it on each proc
    const auto start = std::chrono::high_resolution_clock::now();
    const auto _ = mpi::block_scatter(std::span{local_values}, values_per_rank, 0, MPI_COMM_WORLD);
    const auto end = std::chrono::high_resolution_clock::now();

    // Now get the max time across all procs:
    // for better or for worse, the slowest processor is the one that is
    // holding back the others in the benchmark.
    const auto duration = std::chrono::duration_cast<std::chrono::duration<double>>(end - start);
    const auto elapsed_seconds = duration.count();

    double max_elapsed_second{};
    MPI_Allreduce(&elapsed_seconds, &max_elapsed_second, 1, MPI_DOUBLE, MPI_MAX, MPI_COMM_WORLD);

    return max_elapsed_second;
}

void shuffle_from_N_to_one(benchmark::State &state) {
    const auto num_global_values = static_cast<int>(state.range(0));

    const auto num_ranks = mpi::get_num_ranks(MPI_COMM_WORLD).value();

    if (num_global_values % num_ranks != 0) {
        throw std::runtime_error("Number of values not divisible by number of ranks");
    }

    const auto values_per_rank = num_global_values / num_ranks;
    const auto original_values = std::vector<SendType>(values_per_rank);

    const auto initial_processor_grid = ProcessorGrid{num_ranks};
    const auto initial_distribution = BlockWise{{num_global_values}, initial_processor_grid};
    const auto initial_context = Context{initial_distribution, MPI_COMM_WORLD};

    const auto final_processor_grid = ProcessorGrid{1};
    const auto final_distribution = BlockWise{{num_global_values}, final_processor_grid};
    const auto final_context = Context{final_distribution, MPI_COMM_WORLD};

    while (state.KeepRunning()) {
        state.SetIterationTime(time_shuffle(original_values, initial_context, final_context));
    }
}

template<typename T>
void shuffle_serialization_from_N_to_one(benchmark::State &state) {
    const auto num_global_values = static_cast<int>(state.range(0));

    const auto num_ranks = mpi::get_num_ranks(MPI_COMM_WORLD).value();

    if (num_global_values % num_ranks != 0) {
        throw std::runtime_error("Number of values not divisible by number of ranks");
    }

    const auto values_per_rank = num_global_values / num_ranks;
    const auto original_values = std::vector<T>(values_per_rank);

    const auto initial_processor_grid = ProcessorGrid{num_ranks};
    const auto initial_distribution = BlockWise{{num_global_values}, initial_processor_grid};
    const auto initial_context = Context{initial_distribution, MPI_COMM_WORLD};

    const auto final_processor_grid = ProcessorGrid{1};
    const auto final_distribution = BlockWise{{num_global_values}, final_processor_grid};
    const auto final_context = Context{final_distribution, MPI_COMM_WORLD};

    while (state.KeepRunning()) {
        state.SetIterationTime(time_shuffle(original_values, initial_context, final_context));
    }
}

void shuffle_from_one_to_N(benchmark::State &state) {
    const auto num_global_values = static_cast<int>(state.range(0));

    const auto num_ranks = mpi::get_num_ranks(MPI_COMM_WORLD).value();

    if (num_global_values % num_ranks != 0) {
        throw std::runtime_error("Number of values not divisible by number of ranks");
    }

    const auto original_values = reshuffle::mpi::is_root(MPI_COMM_WORLD)
                                         ? std::vector<SendType>(num_global_values)
                                         : std::vector<SendType>{};

    const auto initial_processor_grid = ProcessorGrid{1};
    const auto initial_distribution = BlockWise{{num_global_values}, initial_processor_grid};
    const auto initial_context = Context{initial_distribution, MPI_COMM_WORLD};

    const auto final_processor_grid = ProcessorGrid{num_ranks};
    const auto final_distribution = BlockWise{{num_global_values}, final_processor_grid};
    const auto final_context = Context{final_distribution, MPI_COMM_WORLD};

    while (state.KeepRunning()) {
        state.SetIterationTime(time_shuffle(original_values, initial_context, final_context));
    }
}

template<typename T>
void shuffle_serialization_from_one_to_N(benchmark::State &state) {
    const auto num_global_values = static_cast<int>(state.range(0));

    const auto num_ranks = mpi::get_num_ranks(MPI_COMM_WORLD).value();

    if (num_global_values % num_ranks != 0) {
        throw std::runtime_error("Number of values not divisible by number of ranks");
    }

    const auto original_values = reshuffle::mpi::is_root(MPI_COMM_WORLD)
                                         ? std::vector<T>(num_global_values)
                                         : std::vector<T>{};

    const auto initial_processor_grid = ProcessorGrid{1};
    const auto initial_distribution = BlockWise{{num_global_values}, initial_processor_grid};
    const auto initial_context = Context{initial_distribution, MPI_COMM_WORLD};

    const auto final_processor_grid = ProcessorGrid{num_ranks};
    const auto final_distribution = BlockWise{{num_global_values}, final_processor_grid};
    const auto final_context = Context{final_distribution, MPI_COMM_WORLD};

    while (state.KeepRunning()) {
        state.SetIterationTime(time_shuffle(original_values, initial_context, final_context));
    }
}

template<typename T>
void shuffle_scatter_from_one_to_N(benchmark::State &state) {
    const auto num_global_values = static_cast<int>(state.range(0));

    const auto num_ranks = mpi::get_num_ranks(MPI_COMM_WORLD).value();

    if (num_global_values % num_ranks != 0) {
        throw std::runtime_error("Number of values not divisible by number of ranks");
    }

    auto original_values =
            mpi::is_root(MPI_COMM_WORLD) ? std::vector<T>(num_global_values) : std::vector<T>{};

    const auto num_values_per_rank = num_global_values / num_ranks;
    auto values_per_rank = std::map<RankId, int>{};
    for (int rank = 0; rank < num_ranks; ++rank) { values_per_rank[rank] = num_values_per_rank; }

    while (state.KeepRunning()) {
        state.SetIterationTime(time_scatter(original_values, values_per_rank));
    }
}

void shuffle_from_N_to_N_same_distribution(benchmark::State &state) {
    const auto num_global_values = static_cast<int>(state.range(0));

    const auto num_ranks = mpi::get_num_ranks(MPI_COMM_WORLD).value();

    if (num_global_values % num_ranks != 0) {
        throw std::runtime_error("Number of values not divisible by number of ranks");
    }

    const auto values_per_rank = num_global_values / num_ranks;
    const auto original_values = std::vector<SendType>(values_per_rank);

    const auto initial_processor_grid = ProcessorGrid{num_ranks};
    const auto initial_distribution = BlockWise{{num_global_values}, initial_processor_grid};
    const auto initial_context = Context{initial_distribution, MPI_COMM_WORLD};

    while (state.KeepRunning()) {
        state.SetIterationTime(time_shuffle(original_values, initial_context, initial_context));
    }
}

void shuffle_from_N_to_N(benchmark::State &state) {
    const auto num_global_values = static_cast<int>(state.range(0));

    const auto num_ranks = mpi::get_num_ranks(MPI_COMM_WORLD).value();

    if (num_global_values % num_ranks != 0) {
        throw std::runtime_error("Number of values not divisible by number of ranks");
    }

    const auto values_per_rank = num_global_values / num_ranks;
    const auto original_values = std::vector<SendType>(values_per_rank);

    const auto initial_processor_grid = ProcessorGrid{num_ranks};
    const auto initial_distribution = BlockWise{{num_global_values}, initial_processor_grid};
    const auto initial_context = Context{initial_distribution, MPI_COMM_WORLD};

    const auto final_processor_grid = ProcessorGrid{num_ranks};
    const auto final_distribution = BlockCyclic{{num_global_values}, {10}, final_processor_grid};
    const auto final_context = Context{final_distribution, MPI_COMM_WORLD};

    while (state.KeepRunning()) {
        state.SetIterationTime(time_shuffle(original_values, initial_context, final_context));
    }
}

template<typename T>
void shuffle_serialization_from_N_to_N(benchmark::State &state) {
    const auto num_global_values = static_cast<int>(state.range(0));

    const auto num_ranks = mpi::get_num_ranks(MPI_COMM_WORLD).value();

    if (num_global_values % num_ranks != 0) {
        throw std::runtime_error("Number of values not divisible by number of ranks");
    }

    const auto values_per_rank = num_global_values / num_ranks;
    const auto original_values = std::vector<T>(values_per_rank);

    const auto initial_processor_grid = ProcessorGrid{num_ranks};
    const auto initial_distribution = BlockWise{{num_global_values}, initial_processor_grid};
    const auto initial_context = Context{initial_distribution, MPI_COMM_WORLD};

    const auto final_processor_grid = ProcessorGrid{num_ranks};
    const auto final_distribution = BlockCyclic{{num_global_values}, {10}, final_processor_grid};
    const auto final_context = Context{final_distribution, MPI_COMM_WORLD};

    while (state.KeepRunning()) {
        state.SetIterationTime(time_shuffle(original_values, initial_context, final_context));
    }
}

void shuffle_reduction(benchmark::State &state) {
    const auto num_global_values = static_cast<int>(state.range(0));

    const auto num_ranks = mpi::get_num_ranks(MPI_COMM_WORLD).value();

    if (num_global_values % num_ranks != 0) {
        throw std::runtime_error("Number of values not divisible by number of ranks");
    }

    if (num_ranks < 2) {
        throw std::runtime_error("You need to use at least two ranks for this benchmark");
    }

    const auto values_per_rank = num_global_values / num_ranks;
    const auto original_values = std::vector<SendType>(values_per_rank);

    const auto initial_processor_grid = ProcessorGrid{num_ranks};
    const auto initial_distribution = BlockWise{{num_global_values}, initial_processor_grid};
    const auto initial_context = Context{initial_distribution, MPI_COMM_WORLD};

    const auto final_processor_grid = ProcessorGrid{num_ranks / 2};
    const auto final_distribution = BlockWise{{num_global_values}, final_processor_grid};
    const auto final_context = Context{final_distribution, MPI_COMM_WORLD};

    while (state.KeepRunning()) {
        state.SetIterationTime(time_shuffle(original_values, initial_context, final_context));
    }
}

// The dimensions of the values that rank has in distribution (zero if it has none)
template<std::size_t N>
auto get_local_dimensions(const DataDistribution<N> &distribution, const RankId rank)
        -> std::array<std::size_t, N> {
    const auto local_grid =
            distribution.get_grid_layout().get_local_grid(rank, distribution.get_processor_grid());
    auto dimensions = std::array<std::size_t, N>{};
    for (std::size_t dim = 0; dim < N; ++dim) {
        for (const auto &block: local_grid.get_blocks()[dim]) {
            dimensions[dim] += static_cast<std::size_t>(block.get_interval().get_length());
        }
    }
    return dimensions;
}

// A processor grid for num_ranks ranks that is as square as possible
auto get_2D_processor_grid(const int num_ranks) -> ProcessorGrid<2> {
    auto num_rows = static_cast<int>(std::sqrt(num_ranks));
    while (num_ranks % num_rows != 0) { --num_rows; }
    return ProcessorGrid{num_rows, num_ranks / num_rows};
}

// Times shuffling, from initial_distribution to final_distribution, the values of a square matrix of doubles whose
// side is the benchmark's argument
template<std::size_t N>
void run_shuffle_benchmark(benchmark::State &state, const DataDistribution<N> &initial_distribution,
                           const DataDistribution<N> &final_distribution) {
    const auto rank = mpi::get_rank_id(MPI_COMM_WORLD).value();
    const auto local_dimensions = get_local_dimensions(initial_distribution, rank);
    const auto num_local_values =
            std::ranges::fold_left(local_dimensions, std::size_t{1}, std::multiplies{});
    const auto local_values = std::vector<SendType>(num_local_values);

    const auto initial_context = Context{initial_distribution, MPI_COMM_WORLD};
    const auto final_context = Context{final_distribution, MPI_COMM_WORLD};

    while (state.KeepRunning()) {
        const auto start = std::chrono::high_resolution_clock::now();
        const auto _ = shuffle(std::mdspan{local_values.data(), local_dimensions}, initial_context,
                               final_context);
        const auto end = std::chrono::high_resolution_clock::now();

        const auto elapsed_seconds =
                std::chrono::duration_cast<std::chrono::duration<double>>(end - start).count();
        double max_elapsed_seconds{};
        MPI_Allreduce(&elapsed_seconds, &max_elapsed_seconds, 1, MPI_DOUBLE, MPI_MAX,
                      MPI_COMM_WORLD);
        state.SetIterationTime(max_elapsed_seconds);
    }
}

constexpr auto BLOCK_SIDE_2D = 10;

// From a block-wise to a block-cyclic distribution, over the same ranks: many small blocks
void shuffle_2D_from_N_to_N(benchmark::State &state) {
    const auto side = static_cast<int>(state.range(0));
    const auto processor_grid = get_2D_processor_grid(mpi::get_num_ranks(MPI_COMM_WORLD).value());
    run_shuffle_benchmark(
            state, BlockWise{{side, side}, processor_grid},
            BlockCyclic{{side, side}, {BLOCK_SIDE_2D, BLOCK_SIDE_2D}, processor_grid});
}

// Gather: from all the ranks to one
void shuffle_2D_from_N_to_one(benchmark::State &state) {
    const auto side = static_cast<int>(state.range(0));
    const auto processor_grid = get_2D_processor_grid(mpi::get_num_ranks(MPI_COMM_WORLD).value());
    run_shuffle_benchmark(state, BlockWise{{side, side}, processor_grid},
                          BlockWise{{side, side}, ProcessorGrid{1, 1}});
}

// Scatter: from one rank to a block-wise distribution over all of them (done by the ScatterExchanger)
void shuffle_2D_from_one_to_N(benchmark::State &state) {
    const auto side = static_cast<int>(state.range(0));
    const auto processor_grid = get_2D_processor_grid(mpi::get_num_ranks(MPI_COMM_WORLD).value());
    run_shuffle_benchmark(state, BlockWise{{side, side}, ProcessorGrid{1, 1}},
                          BlockWise{{side, side}, processor_grid});
}

// From one rank to a block-cyclic distribution over all of them (done by the GeneralDataExchanger)
void shuffle_2D_from_one_to_N_block_cyclic(benchmark::State &state) {
    const auto side = static_cast<int>(state.range(0));
    const auto processor_grid = get_2D_processor_grid(mpi::get_num_ranks(MPI_COMM_WORLD).value());
    run_shuffle_benchmark(
            state, BlockWise{{side, side}, ProcessorGrid{1, 1}},
            BlockCyclic{{side, side}, {BLOCK_SIDE_2D, BLOCK_SIDE_2D}, processor_grid});
}

// From strips of rows to strips of columns, as in a distributed transpose (e.g. in FFTs): every rank sends a
// strided sub-matrix to every other rank
void shuffle_2D_rows_to_columns(benchmark::State &state) {
    const auto side = static_cast<int>(state.range(0));
    const auto num_ranks = mpi::get_num_ranks(MPI_COMM_WORLD).value();
    run_shuffle_benchmark(state, BlockWise{{side, side}, ProcessorGrid{num_ranks, 1}},
                          BlockWise{{side, side}, ProcessorGrid{1, num_ranks}});
}

constexpr auto START = 1'000;
constexpr auto LIMIT = 502'000;
constexpr auto STEP = 50'000;

BENCHMARK(shuffle_from_N_to_one)->UseManualTime()->DenseRange(START, LIMIT, STEP);
BENCHMARK(shuffle_serialization_from_N_to_one<SerializationType>)
        ->Name("shuffle_serialization_from_N_to_one")
        ->UseManualTime()
        ->DenseRange(START, LIMIT, STEP);
BENCHMARK(shuffle_serialization_from_N_to_one<TriviallyCopyableType>)
        ->Name("shuffle_serialization_from_N_to_one_trivially_copyable")
        ->UseManualTime()
        ->DenseRange(START, LIMIT, STEP);
BENCHMARK(shuffle_from_one_to_N)->UseManualTime()->DenseRange(START, LIMIT, STEP);
BENCHMARK(shuffle_serialization_from_one_to_N<SerializationType>)
        ->Name("shuffle_serialization_from_one_to_N")
        ->UseManualTime()
        ->DenseRange(START, LIMIT, STEP);
BENCHMARK(shuffle_serialization_from_one_to_N<TriviallyCopyableType>)
        ->Name("shuffle_serialization_from_one_to_N_trivially_copyable")
        ->UseManualTime()
        ->DenseRange(START, LIMIT, STEP);
BENCHMARK(shuffle_scatter_from_one_to_N<SerializationType>)
        ->Name("shuffle_scatter_from_one_to_N")
        ->UseManualTime()
        ->DenseRange(START, LIMIT, STEP);
BENCHMARK(shuffle_scatter_from_one_to_N<TriviallyCopyableType>)
        ->Name("shuffle_scatter_from_one_to_N_trivially_copyable")
        ->UseManualTime()
        ->DenseRange(START, LIMIT, STEP);
BENCHMARK(shuffle_reduction)->UseManualTime()->DenseRange(START, LIMIT, STEP);
BENCHMARK(shuffle_from_N_to_N_same_distribution)->UseManualTime()->DenseRange(START, LIMIT, STEP);
BENCHMARK(shuffle_from_N_to_N)->UseManualTime()->DenseRange(START, LIMIT, STEP);
BENCHMARK(shuffle_serialization_from_N_to_N<SerializationType>)
        ->Name("shuffle_serialization_from_N_to_N")
        ->UseManualTime()
        ->DenseRange(START, LIMIT, STEP);
BENCHMARK(shuffle_serialization_from_N_to_N<TriviallyCopyableType>)
        ->Name("shuffle_serialization_from_N_to_N_trivially_copyable")
        ->UseManualTime()
        ->DenseRange(START, LIMIT, STEP);

// The benchmark argument is the side of the square matrix: from 10 000 to 1 210 000 values
constexpr auto START_2D = 100;
constexpr auto LIMIT_2D = 1'100;
constexpr auto STEP_2D = 250;

BENCHMARK(shuffle_2D_from_N_to_N)->UseManualTime()->DenseRange(START_2D, LIMIT_2D, STEP_2D);
BENCHMARK(shuffle_2D_from_N_to_one)->UseManualTime()->DenseRange(START_2D, LIMIT_2D, STEP_2D);
BENCHMARK(shuffle_2D_from_one_to_N)->UseManualTime()->DenseRange(START_2D, LIMIT_2D, STEP_2D);
BENCHMARK(shuffle_2D_from_one_to_N_block_cyclic)
        ->UseManualTime()
        ->DenseRange(START_2D, LIMIT_2D, STEP_2D);
BENCHMARK(shuffle_2D_rows_to_columns)->UseManualTime()->DenseRange(START_2D, LIMIT_2D, STEP_2D);

// The main is rewritten to allow for MPI initializing and for selecting a
// reporter according to the process rank
int main(int argc, char **argv) {

    MPI_Init(&argc, &argv);

    benchmark::Initialize(&argc, argv);

    if (reshuffle::mpi::is_root(MPI_COMM_WORLD))
        // root process will use a reporter from the usual set provided by
        // ::benchmark
        benchmark::RunSpecifiedBenchmarks();
    else {
        // reporting from other processes is disabled by passing a custom reporter
        NullReporter null;
        benchmark::RunSpecifiedBenchmarks(&null);
    }

    MPI_Finalize();
    return 0;
}