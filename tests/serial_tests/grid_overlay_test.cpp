#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <reshuffle/grid_overlay.hpp>

using namespace reshuffle;
using namespace reshuffle::internal;

using testing::Eq;
using testing::UnorderedElementsAreArray;

TEST(GridOverlay, IsConstructedWithTwoGridLayouts) {
    const auto origin_blocks = std::vector{{Block{{0, 2}, 0}, Block{{2, 4}, 1}}};
    const auto origin_grid = GridLayout(std::array{origin_blocks});

    const auto target_blocks = std::vector{{Block{{0, 1}, 0}, Block{{1, 2}, 1}, Block{{2, 4}, 1}}};
    const auto target_grid = GridLayout(std::array{target_blocks});

    const auto overlay = GridOverlay{origin_grid, target_grid};
}

TEST(GridOverlay, HasCoordinatesOwnersOriginGrid) {
    const auto origin_blocks = std::vector{{Block{{0, 2}, 0}, Block{{2, 4}, 1}}};
    const auto origin_grid = GridLayout(std::array{origin_blocks});

    const auto target_blocks = std::vector{{Block{{0, 4}, 0}}};
    const auto target_grid = GridLayout(std::array{target_blocks});

    const auto overlay = GridOverlay{origin_grid, target_grid};

    const auto expected = std::vector{Coordinates{0}, Coordinates{1}};
    EXPECT_THAT(overlay.get_coordinates_owners_origin_grid(), Eq(expected));
}

TEST(GridOverlay, HasCoordinatesOwnersTargetGrid) {
    const auto origin_blocks = std::vector{{Block{{0, 2}, 0}, Block{{2, 4}, 1}}};
    const auto origin_grid = GridLayout(std::array{origin_blocks});

    const auto target_blocks = std::vector{{Block{{0, 4}, 0}}};
    const auto target_grid = GridLayout(std::array{target_blocks});

    const auto overlay = GridOverlay{origin_grid, target_grid};

    const auto expected = std::vector{Coordinates{0}, Coordinates{0}};
    EXPECT_THAT(overlay.get_coordinates_owners_target_grid(), Eq(expected));
}

TEST(GridOverlay, HasMultidimensionalBlocksOrigin) {
    // 0     2     4
    // |--0--|--1--|
    const auto origin_blocks = std::vector{{Block{{0, 2}, 0}, Block{{2, 4}, 1}}};
    const auto origin_grid = GridLayout(std::array{origin_blocks});

    // 0           4
    // |-----0-----|
    const auto target_blocks = std::vector{{Block{{0, 4}, 0}}};
    const auto target_grid = GridLayout(std::array{target_blocks});

    // 0     2     4
    // |-----|-----|
    const auto overlay = GridOverlay{origin_grid, target_grid};

    // 0     2     4
    // |--0--|--1--|
    const auto expected = std::vector{MultidimensionalBlock{Block{{0, 2}, 0}},
                                      MultidimensionalBlock{Block{{2, 4}, 1}}};

    EXPECT_THAT(overlay.get_multidimensional_blocks_origin(), Eq(expected));
}

TEST(GridOverlay, HasMultidimensionalBlocksTarget) {
    // 0     2     4
    // |--0--|--1--|
    const auto origin_blocks = std::vector{{Block{{0, 2}, 0}, Block{{2, 4}, 1}}};
    const auto origin_grid = GridLayout(std::array{origin_blocks});

    // 0           4
    // |-----0-----|
    const auto target_blocks = std::vector{{Block{{0, 4}, 0}}};
    const auto target_grid = GridLayout(std::array{target_blocks});

    // 0     2     4
    // |-----|-----|
    const auto overlay = GridOverlay{origin_grid, target_grid};

    // 0     2     4
    // |--0--|--0--|
    const auto expected = std::vector{MultidimensionalBlock{Block{{0, 2}, 0}},
                                      MultidimensionalBlock{Block{{2, 4}, 0}}};

    EXPECT_THAT(overlay.get_multidimensional_blocks_target(), Eq(expected));
}

TEST(GridOverlay, WorksIn2D) {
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
    const auto overlay = GridOverlay{origin_grid, target_grid};

    const auto expected_multidimensional_blocks_origin =
            std::vector{MultidimensionalBlock{Block{{0, 3}, 0}, Block{{0, 2}, 0}},
                        MultidimensionalBlock{Block{{0, 3}, 0}, Block{{2, 4}, 0}},
                        MultidimensionalBlock{Block{{0, 3}, 0}, Block{{4, 6}, 1}},
                        MultidimensionalBlock{Block{{3, 5}, 0}, Block{{0, 2}, 0}},
                        MultidimensionalBlock{Block{{3, 5}, 0}, Block{{2, 4}, 0}},
                        MultidimensionalBlock{Block{{3, 5}, 0}, Block{{4, 6}, 1}},
                        MultidimensionalBlock{Block{{5, 6}, 1}, Block{{0, 2}, 0}},
                        MultidimensionalBlock{Block{{5, 6}, 1}, Block{{2, 4}, 0}},
                        MultidimensionalBlock{Block{{5, 6}, 1}, Block{{4, 6}, 1}}};

    EXPECT_THAT(overlay.get_multidimensional_blocks_origin(),
                UnorderedElementsAreArray(expected_multidimensional_blocks_origin));

    const auto expected_multidimensional_blocks_target =
            std::vector{MultidimensionalBlock{Block{{0, 3}, 0}, Block{{0, 2}, 0}},
                        MultidimensionalBlock{Block{{0, 3}, 0}, Block{{2, 4}, 1}},
                        MultidimensionalBlock{Block{{0, 3}, 0}, Block{{4, 6}, 1}},
                        MultidimensionalBlock{Block{{3, 5}, 1}, Block{{0, 2}, 0}},
                        MultidimensionalBlock{Block{{3, 5}, 1}, Block{{2, 4}, 1}},
                        MultidimensionalBlock{Block{{3, 5}, 1}, Block{{4, 6}, 1}},
                        MultidimensionalBlock{Block{{5, 6}, 1}, Block{{0, 2}, 0}},
                        MultidimensionalBlock{Block{{5, 6}, 1}, Block{{2, 4}, 1}},
                        MultidimensionalBlock{Block{{5, 6}, 1}, Block{{4, 6}, 1}}};

    EXPECT_THAT(overlay.get_multidimensional_blocks_target(),
                UnorderedElementsAreArray(expected_multidimensional_blocks_target));
}
TEST(GridOverlay, HasNumberOfOverlaysIn1D) {
    // 0     2     4
    // |--0--|--1--|
    const auto origin_blocks = std::vector{{Block{{0, 2}, 0}, Block{{2, 4}, 1}}};
    const auto origin_grid = GridLayout(std::array{origin_blocks});

    // 0  1  2     4
    // |0-|1-|--1--|
    const auto target_blocks = std::vector{{Block{{0, 1}, 0}, Block{{1, 2}, 1}, Block{{2, 4}, 1}}};
    const auto target_grid = GridLayout(std::array{target_blocks});

    // 0  1  2     4
    // |--|--|-----|
    const auto overlay = GridOverlay{origin_grid, target_grid};

    EXPECT_THAT(overlay.get_num_overlays(), Eq(3));
}

TEST(GridOverlay, HasNumberOfOverlaysIn2D) {
    // Same grids as in WorksIn2D: 3 overlays in each dimension
    const auto origin_blocks_x = std::vector{Block{{0, 4}, 0}, Block{{4, 6}, 1}};
    const auto origin_blocks_y = std::vector{Block{{0, 5}, 0}, Block{{5, 6}, 1}};
    const auto origin_grid = GridLayout(std::array{origin_blocks_y, origin_blocks_x});

    const auto target_blocks_x = std::vector{Block{{0, 2}, 0}, Block{{2, 6}, 1}};
    const auto target_blocks_y = std::vector{Block{{0, 3}, 0}, Block{{3, 6}, 1}};
    const auto target_grid = GridLayout(std::array{target_blocks_y, target_blocks_x});

    const auto overlay = GridOverlay{origin_grid, target_grid};

    EXPECT_THAT(overlay.get_num_overlays(), Eq(9));
}

TEST(GridOverlay, HasNumberOfOverlaysIn3D) {
    // Overlays per dimension: 2 (z), 1 (y) and 3 (x)
    const auto origin_blocks_z = std::vector{Block{{0, 2}, 0}, Block{{2, 4}, 1}};
    const auto origin_blocks_y = std::vector{Block{{0, 3}, 0}};
    const auto origin_blocks_x = std::vector{Block{{0, 1}, 0}, Block{{1, 3}, 1}};
    const auto origin_grid =
            GridLayout(std::array{origin_blocks_z, origin_blocks_y, origin_blocks_x});

    const auto target_blocks_z = std::vector{Block{{0, 4}, 0}};
    const auto target_blocks_y = std::vector{Block{{0, 3}, 0}};
    const auto target_blocks_x = std::vector{Block{{0, 2}, 0}, Block{{2, 3}, 1}};
    const auto target_grid =
            GridLayout(std::array{target_blocks_z, target_blocks_y, target_blocks_x});

    const auto overlay = GridOverlay{origin_grid, target_grid};

    EXPECT_THAT(overlay.get_num_overlays(), Eq(6));
}

TEST(GridOverlay, ForEachOverlayVisitsEveryOverlayIn1D) {
    // 0     2     4
    // |--0--|--1--|
    const auto origin_blocks = std::vector{{Block{{0, 2}, 0}, Block{{2, 4}, 1}}};
    const auto origin_grid = GridLayout(std::array{origin_blocks});

    // 0  1  2     4
    // |0-|1-|--1--|
    const auto target_blocks = std::vector{{Block{{0, 1}, 0}, Block{{1, 2}, 1}, Block{{2, 4}, 1}}};
    const auto target_grid = GridLayout(std::array{target_blocks});

    const auto overlay = GridOverlay{origin_grid, target_grid};

    auto visited = std::vector<MultidimensionalOverlay<1>>{};
    overlay.for_each_overlay([&visited](const auto &o) { visited.push_back(o); });

    const auto expected =
            std::vector{MultidimensionalOverlay<1>{
                                BlockOverlay{.interval = {0, 1}, .id_origin = 0, .id_target = 0}},
                        MultidimensionalOverlay<1>{
                                BlockOverlay{.interval = {1, 2}, .id_origin = 0, .id_target = 1}},
                        MultidimensionalOverlay<1>{
                                BlockOverlay{.interval = {2, 4}, .id_origin = 1, .id_target = 1}}};

    EXPECT_THAT(visited, Eq(expected));
}

TEST(GridOverlay, ForEachOverlayVisitsTheLastDimensionFastestIn2D) {
    // Same grids as in WorksIn2D. The overlays are, in dimension 0 (rows):
    //   [0, 3): origin 0, target 0 | [3, 5): origin 0, target 1 | [5, 6): origin 1, target 1
    // and in dimension 1 (columns):
    //   [0, 2): origin 0, target 0 | [2, 4): origin 0, target 1 | [4, 6): origin 1, target 1
    const auto origin_blocks_x = std::vector{Block{{0, 4}, 0}, Block{{4, 6}, 1}};
    const auto origin_blocks_y = std::vector{Block{{0, 5}, 0}, Block{{5, 6}, 1}};
    const auto origin_grid = GridLayout(std::array{origin_blocks_y, origin_blocks_x});

    const auto target_blocks_x = std::vector{Block{{0, 2}, 0}, Block{{2, 6}, 1}};
    const auto target_blocks_y = std::vector{Block{{0, 3}, 0}, Block{{3, 6}, 1}};
    const auto target_grid = GridLayout(std::array{target_blocks_y, target_blocks_x});

    const auto overlay = GridOverlay{origin_grid, target_grid};

    auto visited = std::vector<MultidimensionalOverlay<2>>{};
    overlay.for_each_overlay([&visited](const auto &o) { visited.push_back(o); });

    const auto rows = std::array{BlockOverlay{.interval = {0, 3}, .id_origin = 0, .id_target = 0},
                                 BlockOverlay{.interval = {3, 5}, .id_origin = 0, .id_target = 1},
                                 BlockOverlay{.interval = {5, 6}, .id_origin = 1, .id_target = 1}};
    const auto columns =
            std::array{BlockOverlay{.interval = {0, 2}, .id_origin = 0, .id_target = 0},
                       BlockOverlay{.interval = {2, 4}, .id_origin = 0, .id_target = 1},
                       BlockOverlay{.interval = {4, 6}, .id_origin = 1, .id_target = 1}};

    // The order matters: the exchange unpacks the blocks in the order in which they are packed
    const auto expected = std::vector{MultidimensionalOverlay<2>{rows[0], columns[0]},
                                      MultidimensionalOverlay<2>{rows[0], columns[1]},
                                      MultidimensionalOverlay<2>{rows[0], columns[2]},
                                      MultidimensionalOverlay<2>{rows[1], columns[0]},
                                      MultidimensionalOverlay<2>{rows[1], columns[1]},
                                      MultidimensionalOverlay<2>{rows[1], columns[2]},
                                      MultidimensionalOverlay<2>{rows[2], columns[0]},
                                      MultidimensionalOverlay<2>{rows[2], columns[1]},
                                      MultidimensionalOverlay<2>{rows[2], columns[2]}};

    EXPECT_THAT(visited, Eq(expected));
}

TEST(GridOverlay, ForEachOverlayVisitsTheLastDimensionFastestIn3D) {
    // Overlays per dimension: [0, 2) and [2, 4) (z), [0, 3) (y), and [0, 1), [1, 2) and [2, 3) (x)
    const auto origin_blocks_z = std::vector{Block{{0, 2}, 0}, Block{{2, 4}, 1}};
    const auto origin_blocks_y = std::vector{Block{{0, 3}, 0}};
    const auto origin_blocks_x = std::vector{Block{{0, 1}, 0}, Block{{1, 3}, 1}};
    const auto origin_grid =
            GridLayout(std::array{origin_blocks_z, origin_blocks_y, origin_blocks_x});

    const auto target_blocks_z = std::vector{Block{{0, 4}, 0}};
    const auto target_blocks_y = std::vector{Block{{0, 3}, 0}};
    const auto target_blocks_x = std::vector{Block{{0, 2}, 0}, Block{{2, 3}, 1}};
    const auto target_grid =
            GridLayout(std::array{target_blocks_z, target_blocks_y, target_blocks_x});

    const auto overlay = GridOverlay{origin_grid, target_grid};

    auto visited_intervals = std::vector<std::array<Interval, 3>>{};
    overlay.for_each_overlay([&visited_intervals](const auto &o) {
        visited_intervals.push_back({o[0].interval, o[1].interval, o[2].interval});
    });

    const auto expected =
            std::vector<std::array<Interval, 3>>{{Interval{0, 2}, Interval{0, 3}, Interval{0, 1}},
                                                 {Interval{0, 2}, Interval{0, 3}, Interval{1, 2}},
                                                 {Interval{0, 2}, Interval{0, 3}, Interval{2, 3}},
                                                 {Interval{2, 4}, Interval{0, 3}, Interval{0, 1}},
                                                 {Interval{2, 4}, Interval{0, 3}, Interval{1, 2}},
                                                 {Interval{2, 4}, Interval{0, 3}, Interval{2, 3}}};

    EXPECT_THAT(visited_intervals, Eq(expected));
}

TEST(GridOverlay, ForEachOverlayAgreesWithTheGetters) {
    // Same grids as in WorksIn2D
    const auto origin_blocks_x = std::vector{Block{{0, 4}, 0}, Block{{4, 6}, 1}};
    const auto origin_blocks_y = std::vector{Block{{0, 5}, 0}, Block{{5, 6}, 1}};
    const auto origin_grid = GridLayout(std::array{origin_blocks_y, origin_blocks_x});

    const auto target_blocks_x = std::vector{Block{{0, 2}, 0}, Block{{2, 6}, 1}};
    const auto target_blocks_y = std::vector{Block{{0, 3}, 0}, Block{{3, 6}, 1}};
    const auto target_grid = GridLayout(std::array{target_blocks_y, target_blocks_x});

    const auto overlay = GridOverlay{origin_grid, target_grid};

    auto blocks_origin = std::vector<MultidimensionalBlock<2>>{};
    auto blocks_target = std::vector<MultidimensionalBlock<2>>{};
    auto coordinates_origin = std::vector<Coordinates<2>>{};
    auto coordinates_target = std::vector<Coordinates<2>>{};
    overlay.for_each_overlay([&](const auto &o) {
        blocks_origin.push_back(get_multidimensional_block_origin(o));
        blocks_target.push_back(get_multidimensional_block_target(o));
        coordinates_origin.push_back(get_coordinates_origin(o));
        coordinates_target.push_back(get_coordinates_target(o));
    });

    EXPECT_THAT(blocks_origin.size(), Eq(overlay.get_num_overlays()));
    EXPECT_THAT(blocks_origin, Eq(overlay.get_multidimensional_blocks_origin()));
    EXPECT_THAT(blocks_target, Eq(overlay.get_multidimensional_blocks_target()));
    EXPECT_THAT(coordinates_origin, Eq(overlay.get_coordinates_owners_origin_grid()));
    EXPECT_THAT(coordinates_target, Eq(overlay.get_coordinates_owners_target_grid()));
}
