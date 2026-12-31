#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <reshuffle/block_cyclic.hpp>
#include <reshuffle/block_wise.hpp>
#include <reshuffle/data_exchanger.hpp>
#include <reshuffle/grid_overlay.hpp>

#include <string>

using namespace reshuffle;
using namespace reshuffle::internal;

using testing::Eq;
using testing::UnorderedElementsAreArray;

TEST(GetSendAndReceiveBlocks, ReturnsMultidimensionalBlocksToSendAndReceive) {
    // 0     2     4
    // |--0--|--1--|
    const auto origin_blocks = std::vector{Block{{0, 2}, 0}, Block{{2, 4}, 1}};
    const auto origin_grid = GridLayout(std::array{origin_blocks});

    // 0           4
    // |-----0-----|
    const auto target_blocks = std::vector{Block{{0, 4}, 0}};
    const auto target_grid = GridLayout(std::array{target_blocks});

    // The overlaps of both grids:
    // 0     2     4
    // |-----|-----|

    // Rank 0
    const auto expected_send_0 = std::vector{MultidimensionalBlock{Block{{0, 2}, 0}}};
    const auto expected_receive_0 = std::vector{MultidimensionalBlock{Block{{0, 2}, 0}},
                                                MultidimensionalBlock{Block{{2, 4}, 1}}};

    const auto [send_0, receive_0] =
            get_send_and_receive_blocks(origin_grid, target_grid, {0}, {0}, IntervalType::GLOBAL);
    EXPECT_THAT(send_0, Eq(expected_send_0));
    EXPECT_THAT(receive_0, Eq(expected_receive_0));

    // Rank 1
    const auto expected_send_1 = std::vector{MultidimensionalBlock{Block{{2, 4}, 0}}};
    constexpr auto expected_receive_1 = std::vector<MultidimensionalBlock<1>>{};

    const auto [send_1, receive_1] = get_send_and_receive_blocks(
            origin_grid, target_grid, {1}, {INVALID_RANK_ID}, IntervalType::GLOBAL);
    EXPECT_THAT(send_1, Eq(expected_send_1));
    EXPECT_THAT(receive_1, Eq(expected_receive_1));
}

TEST(GetSendAndReceiveBlocks, CanReturnLocalIntervals) {
    // 0     2     4
    // |--0--|--1--|
    const auto origin_blocks = std::vector{Block{{0, 2}, 0}, Block{{2, 4}, 1}};
    const auto origin_grid = GridLayout(std::array{origin_blocks});

    // 0           4
    // |-----0-----|
    const auto target_blocks = std::vector{Block{{0, 4}, 0}};
    const auto target_grid = GridLayout(std::array{target_blocks});

    // The overlaps of both grids:
    // 0     2     4
    // |-----|-----|

    // Rank 1
    const auto expected_send_1 = std::vector{MultidimensionalBlock{Block{{0, 2}, 0}}};
    constexpr auto expected_receive_1 = std::vector<MultidimensionalBlock<1>>{};

    const auto [send_1, receive_1] = get_send_and_receive_blocks(
            origin_grid, target_grid, {1}, {INVALID_RANK_ID}, IntervalType::LOCAL);
    EXPECT_THAT(send_1, Eq(expected_send_1));
    EXPECT_THAT(receive_1, Eq(expected_receive_1));
}

TEST(GetSendAndReceiveBlocks, WorksFromOneToMany) {
    // 0           4
    // |-----1-----|
    const auto origin_blocks = std::vector{Block{{0, 4}, 1}};
    const auto origin_grid = GridLayout(std::array{origin_blocks});

    // 0     2     4
    // |--0--|--1--|
    const auto target_blocks = std::vector{Block{{0, 2}, 0}, Block{{2, 4}, 1}};
    const auto target_grid = GridLayout(std::array{target_blocks});

    // The overlaps of both grids:
    // 0     2     4
    // |-----|-----|

    // Rank 0
    constexpr auto expected_send_0 = std::vector<MultidimensionalBlock<1>>{};
    const auto expected_receive_0 = std::vector{MultidimensionalBlock{Block{{0, 2}, 1}}};

    const auto [send_0, receive_0] = get_send_and_receive_blocks(
            origin_grid, target_grid, {INVALID_RANK_ID}, {0}, IntervalType::GLOBAL);
    EXPECT_THAT(send_0, Eq(expected_send_0));
    EXPECT_THAT(receive_0, Eq(expected_receive_0));

    // Rank 1
    const auto expected_send_1 = std::vector{MultidimensionalBlock{Block{{0, 2}, 0}},
                                             MultidimensionalBlock{Block{{2, 4}, 1}}};
    const auto expected_receive_1 = std::vector{MultidimensionalBlock{Block{{2, 4}, 1}}};

    const auto [send_1, receive_1] =
            get_send_and_receive_blocks(origin_grid, target_grid, {1}, {1}, IntervalType::GLOBAL);
    EXPECT_THAT(send_1, Eq(expected_send_1));
    EXPECT_THAT(receive_1, Eq(expected_receive_1));
}

TEST(GetSendAndReceiveBlocks, WorksIn2D) {
    //                 4        6
    //   +-------------+---------+
    //   |             |         |
    //   |             |         |
    //   |    (0,0)    |  (0,1)  |
    //   |             |         |
    //   |             |         |
    // 5 +-------------+---------+
    //   |    (1,0)    |  (1,1)  |
    // 6 +-------------+---------+
    const auto origin_blocks_x = std::vector{Block{{0, 4}, 0}, Block{{4, 6}, 1}};
    const auto origin_blocks_y = std::vector{Block{{0, 5}, 0}, Block{{5, 6}, 1}};
    const auto origin_grid = GridLayout(std::array{origin_blocks_y, origin_blocks_x});


    //           2              6
    //   +-------+---------------+
    //   |       |               |
    //   | (0,0) |     (0,1)     |
    //   |       |               |
    // 3 +-------+---------------+
    //   |       |               |
    //   | (1,0) |     (1,1)     |
    //   |       |               |
    // 6 +-------+---------------+
    const auto target_blocks_x = std::vector{Block{{0, 2}, 0}, Block{{2, 6}, 1}};
    const auto target_blocks_y = std::vector{Block{{0, 3}, 0}, Block{{3, 6}, 1}};
    const auto target_grid = GridLayout(std::array{target_blocks_y, target_blocks_x});

    // The overlaps of both grids:
    //           2      4       6
    //   +-------+------+--------+
    //   |       |      |        |
    //   |       |      |        |
    //   |       |      |        |
    // 3 +-------+------+--------+
    //   |       |      |        |
    // 5 +-------+------+--------+
    //   |       |      |        |
    // 6 +-------+------+--------+

    // Rank 0 -> (0, 0)
    const auto expected_send_0 =
            std::vector{MultidimensionalBlock{Block{{0, 3}, 0}, Block{{0, 2}, 0}},
                        MultidimensionalBlock{Block{{0, 3}, 0}, Block{{2, 4}, 1}},
                        MultidimensionalBlock{Block{{3, 5}, 1}, Block{{0, 2}, 0}},
                        MultidimensionalBlock{Block{{3, 5}, 1}, Block{{2, 4}, 1}}};
    const auto expected_receive_0 =
            std::vector{MultidimensionalBlock{Block{{0, 3}, 0}, Block{{0, 2}, 0}}};

    const auto [send_0, receive_0] = get_send_and_receive_blocks(origin_grid, target_grid, {0, 0},
                                                                 {0, 0}, IntervalType::GLOBAL);
    EXPECT_THAT(send_0, UnorderedElementsAreArray(expected_send_0));
    EXPECT_THAT(receive_0, UnorderedElementsAreArray(expected_receive_0));

    // Rank 1 -> (0, 1)
    const auto expected_send_1 =
            std::vector{MultidimensionalBlock{Block{{0, 3}, 0}, Block{{4, 6}, 1}},
                        MultidimensionalBlock{Block{{3, 5}, 1}, Block{{4, 6}, 1}}};
    const auto expected_receive_1 =
            std::vector{MultidimensionalBlock{Block{{0, 3}, 0}, Block{{2, 4}, 0}},
                        MultidimensionalBlock{Block{{0, 3}, 0}, Block{{4, 6}, 1}}};

    const auto [send_1, receive_1] = get_send_and_receive_blocks(origin_grid, target_grid, {0, 1},
                                                                 {0, 1}, IntervalType::GLOBAL);
    EXPECT_THAT(send_1, UnorderedElementsAreArray(expected_send_1));
    EXPECT_THAT(receive_1, UnorderedElementsAreArray(expected_receive_1));

    // Rank 2 -> (1, 0)
    const auto expected_send_2 =
            std::vector{MultidimensionalBlock{Block{{5, 6}, 1}, Block{{0, 2}, 0}},
                        MultidimensionalBlock{Block{{5, 6}, 1}, Block{{2, 4}, 1}}};
    const auto expected_receive_2 =
            std::vector{MultidimensionalBlock{Block{{3, 5}, 0}, Block{{0, 2}, 0}},
                        MultidimensionalBlock{Block{{5, 6}, 1}, Block{{0, 2}, 0}}};

    const auto [send_2, receive_2] = get_send_and_receive_blocks(origin_grid, target_grid, {1, 0},
                                                                 {1, 0}, IntervalType::GLOBAL);
    EXPECT_THAT(send_2, UnorderedElementsAreArray(expected_send_2));
    EXPECT_THAT(receive_2, UnorderedElementsAreArray(expected_receive_2));

    // Rank 3 -> (1, 1)
    const auto expected_send_3 =
            std::vector{MultidimensionalBlock{Block{{5, 6}, 1}, Block{{4, 6}, 1}}};
    const auto expected_receive_3 =
            std::vector{MultidimensionalBlock{Block{{3, 5}, 0}, Block{{2, 4}, 0}},
                        MultidimensionalBlock{Block{{5, 6}, 1}, Block{{2, 4}, 0}},
                        MultidimensionalBlock{Block{{3, 5}, 0}, Block{{4, 6}, 1}},
                        MultidimensionalBlock{Block{{5, 6}, 1}, Block{{4, 6}, 1}}};

    const auto [send_3, receive_3] = get_send_and_receive_blocks(origin_grid, target_grid, {1, 1},
                                                                 {1, 1}, IntervalType::GLOBAL);
    EXPECT_THAT(send_3, UnorderedElementsAreArray(expected_send_3));
    EXPECT_THAT(receive_3, UnorderedElementsAreArray(expected_receive_3));
}

TEST(GetSendAndReceiveBlocks, WorkWith2DVerticalSplit) {
    const auto origin_blocks_x = std::vector{Block{{0, 3}, 0}};
    const auto origin_blocks_y = std::vector{Block{{0, 2}, 0}};
    const auto origin_grid = GridLayout(std::array{origin_blocks_y, origin_blocks_x});

    const auto target_blocks_x = std::vector{Block{{0, 2}, 0}, Block{{2, 3}, 1}};
    const auto target_blocks_y = std::vector{Block{{0, 2}, 0}};
    const auto target_grid = GridLayout(std::array{target_blocks_y, target_blocks_x});

    // Rank 0 -> (0, 0)
    const auto expected_send_0 =
            std::vector{MultidimensionalBlock{Block{{0, 2}, 0}, Block{{0, 2}, 0}},
                        MultidimensionalBlock{Block{{0, 2}, 0}, Block{{2, 3}, 1}}};
    const auto expected_receive_0 =
            std::vector{MultidimensionalBlock{Block{{0, 2}, 0}, Block{{0, 2}, 0}}};

    const auto [send_0, receive_0] = get_send_and_receive_blocks(origin_grid, target_grid, {0, 0},
                                                                 {0, 0}, IntervalType::LOCAL);
    EXPECT_THAT(send_0, UnorderedElementsAreArray(expected_send_0));
    EXPECT_THAT(receive_0, UnorderedElementsAreArray(expected_receive_0));

    // Rank 1 -> (0, 1)
    const auto [send_1, receive_1] = get_send_and_receive_blocks(origin_grid, target_grid,
                                                                 {INVALID_RANK_ID, INVALID_RANK_ID},
                                                                 {0, 1}, IntervalType::LOCAL);
    const auto expected_receive_1 =
            std::vector{MultidimensionalBlock{Block{{0, 2}, 0}, Block{{0, 1}, 0}}};
    EXPECT_THAT(receive_1, UnorderedElementsAreArray(expected_receive_1));
    EXPECT_TRUE(send_1.empty());
}
namespace {
    // A brute-force reference for get_send_and_receive_blocks: goes over all the overlays of both grids and keeps the
    // ones whose owner is the rank. Slow, but simple enough to be obviously right
    template<std::size_t N>
    auto get_send_and_receive_blocks_brute_force(const GridLayout<N> &initial_grid_layout,
                                                 const GridLayout<N> &final_grid_layout,
                                                 const Coordinates<N> &rank_initial_grid,
                                                 const Coordinates<N> &rank_final_grid,
                                                 const IntervalType interval_type)
            -> SendReceiveBlocks<N> {
        auto send_blocks = std::vector<MultidimensionalBlock<N>>{};
        auto receive_blocks = std::vector<MultidimensionalBlock<N>>{};

        GridOverlay{initial_grid_layout, final_grid_layout}.for_each_overlay(
                [&](const MultidimensionalOverlay<N> &overlay) {
                    if (get_coordinates_origin(overlay) == rank_initial_grid) {
                        send_blocks.emplace_back(get_multidimensional_block_target(overlay));
                    }
                    if (get_coordinates_target(overlay) == rank_final_grid) {
                        receive_blocks.emplace_back(get_multidimensional_block_origin(overlay));
                    }
                });

        if (interval_type == IntervalType::LOCAL) {
            return {make_contiguous(send_blocks), make_contiguous(receive_blocks)};
        }
        return {send_blocks, receive_blocks};
    }

    // Checks that get_send_and_receive_blocks gives the same blocks, in the same order, as the brute-force reference,
    // for every pair of initial and final ranks (including ranks that are in only one of the grids), and both types of
    // intervals
    template<std::size_t N>
    auto
    expect_same_blocks_as_brute_force(const distribution::DataDistribution<N> &initial_distribution,
                                      const distribution::DataDistribution<N> &final_distribution)
            -> void {
        const auto &initial_grid_layout = initial_distribution.get_grid_layout();
        const auto &final_grid_layout = final_distribution.get_grid_layout();

        const auto &initial_processor_grid = initial_distribution.get_processor_grid();
        const auto &final_processor_grid = final_distribution.get_processor_grid();

        for (auto initial_rank = INVALID_RANK_ID;
             initial_rank < initial_processor_grid.get_num_processors(); ++initial_rank) {
            for (auto final_rank = INVALID_RANK_ID;
                 final_rank < final_processor_grid.get_num_processors(); ++final_rank) {
                const auto initial_coordinates =
                        initial_processor_grid.get_processor_coordinates(initial_rank);
                const auto final_coordinates =
                        final_processor_grid.get_processor_coordinates(final_rank);

                for (const auto interval_type: {IntervalType::LOCAL, IntervalType::GLOBAL}) {
                    SCOPED_TRACE("initial rank " + std::to_string(initial_rank) + ", final rank " +
                                 std::to_string(final_rank) +
                                 (interval_type == IntervalType::LOCAL ? ", LOCAL" : ", GLOBAL"));

                    const auto expected = get_send_and_receive_blocks_brute_force(
                            initial_grid_layout, final_grid_layout, initial_coordinates,
                            final_coordinates, interval_type);
                    const auto actual = get_send_and_receive_blocks(
                            initial_grid_layout, final_grid_layout, initial_coordinates,
                            final_coordinates, interval_type);

                    EXPECT_THAT(actual.send_blocks, Eq(expected.send_blocks));
                    EXPECT_THAT(actual.receive_blocks, Eq(expected.receive_blocks));
                }
            }
        }
    }
}// namespace

TEST(GetSendAndReceiveBlocks, AgreesWithBruteForceFromBlockWiseToBlockCyclic) {
    expect_same_blocks_as_brute_force<1>(distribution::BlockWise{{100}, ProcessorGrid{4}},
                                         distribution::BlockCyclic{{100}, {3}, ProcessorGrid{4}});
}

TEST(GetSendAndReceiveBlocks, AgreesWithBruteForceBetweenBlockCyclics) {
    expect_same_blocks_as_brute_force<1>(distribution::BlockCyclic{{100}, {7}, ProcessorGrid{3}},
                                         distribution::BlockCyclic{{100}, {5}, ProcessorGrid{4}});
}

TEST(GetSendAndReceiveBlocks, AgreesWithBruteForceForTheSameDistribution) {
    const auto distribution = distribution::BlockCyclic{{100}, {10}, ProcessorGrid{4}};
    expect_same_blocks_as_brute_force<1>(distribution, distribution);
}

TEST(GetSendAndReceiveBlocks, AgreesWithBruteForceFromOneToMany) {
    expect_same_blocks_as_brute_force<1>(distribution::BlockWise{{100}, ProcessorGrid{1}},
                                         distribution::BlockWise{{100}, ProcessorGrid{5}});
}

TEST(GetSendAndReceiveBlocks, AgreesWithBruteForceFromManyToOne) {
    expect_same_blocks_as_brute_force<1>(distribution::BlockWise{{100}, ProcessorGrid{5}},
                                         distribution::BlockWise{{100}, ProcessorGrid{1}});
}

TEST(GetSendAndReceiveBlocks, AgreesWithBruteForceWithUnevenBlocks) {
    expect_same_blocks_as_brute_force<1>(distribution::BlockWise{{10}, ProcessorGrid{4}},
                                         distribution::BlockWise{{10}, ProcessorGrid{3}});
}

TEST(GetSendAndReceiveBlocks, AgreesWithBruteForceWhenSomeRanksOwnNothing) {
    // With 3 values over 4 processors, the last processor owns no block
    expect_same_blocks_as_brute_force<1>(distribution::BlockWise{{3}, ProcessorGrid{4}},
                                         distribution::BlockWise{{3}, ProcessorGrid{2}});
}

TEST(GetSendAndReceiveBlocks, AgreesWithBruteForceIn2D) {
    expect_same_blocks_as_brute_force<2>(
            distribution::BlockWise{{10, 12}, ProcessorGrid{2, 3}},
            distribution::BlockCyclic{{10, 12}, {3, 2}, ProcessorGrid{3, 2}});
    expect_same_blocks_as_brute_force<2>(
            distribution::BlockCyclic{{9, 8}, {2, 3}, ProcessorGrid{2, 2}},
            distribution::BlockWise{{9, 8}, ProcessorGrid{1, 4}});
}

TEST(GetSendAndReceiveBlocks, AgreesWithBruteForceIn3D) {
    expect_same_blocks_as_brute_force<3>(
            distribution::BlockWise{{6, 5, 7}, ProcessorGrid{2, 1, 2}},
            distribution::BlockCyclic{{6, 5, 7}, {2, 2, 3}, ProcessorGrid{1, 2, 2}});
}

TEST(GetSendAndReceiveBlocks, ThrowsIfTheGridsDoNotCoverTheSameValues) {
    const auto initial_grid_layout = GridLayout(std::array{std::vector{Block{{0, 4}, 0}}});
    const auto final_grid_layout = GridLayout(std::array{std::vector{Block{{0, 5}, 0}}});

    EXPECT_THROW(const auto _ = get_send_and_receive_blocks(initial_grid_layout, final_grid_layout,
                                                            {0}, {0}, IntervalType::GLOBAL),
                 std::invalid_argument);
}
