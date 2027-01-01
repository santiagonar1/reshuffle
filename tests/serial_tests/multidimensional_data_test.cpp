#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <reshuffle/multidimensional_data.hpp>

#include <numeric>
#include <utility>

using namespace reshuffle::internal;
using namespace reshuffle;

using testing::Eq;

TEST(Get1DData, Returns1DContainerOfMultidimensionalData) {
    const auto original_values = std::vector{1, 2, 3, 4, 5, 6};
    auto multidimensional_data = std::mdspan(original_values.data(), 2, 3);

    EXPECT_THAT(get_1D_data(multidimensional_data), Eq(original_values));
}


TEST(ExtractData, ReturnsTheDataContainedInMultidimensionalBlockRangeIn1DAsASpan) {
    constexpr auto dummy_owner = -1;

    const auto values = std::vector{0, 1, 2, 3, 4, 5};
    auto multidimensional_data = std::mdspan(values.data(), 6);


    const auto block = MultidimensionalBlock<1>{Block{{1, 3}, dummy_owner}};

    auto result_view = extract_data(multidimensional_data, block);
    const auto result = std::vector(result_view.begin(), result_view.end());

    const auto expected = std::vector{1, 2};
    EXPECT_THAT(result, Eq(expected));
}

TEST(ExtractData, ThrowsIfBlockIsOutOfBoundsIn1D) {
    constexpr auto dummy_owner = -1;

    const auto values = std::vector{0, 1, 2, 3, 4, 5};
    auto multidimensional_data = std::mdspan(values.data(), 6);


    const auto out_of_bounds_block =
            MultidimensionalBlock<1>{Block{{1, static_cast<int>(values.size()) + 1}, dummy_owner}};

    EXPECT_THROW(auto _ = extract_data(multidimensional_data, out_of_bounds_block),
                 std::out_of_range);
}

TEST(ExtractData, ReturnsTheDataContainedInMultidimensionalBlockRangeIn2D) {
    constexpr auto dummy_owner = -1;

    const auto values = std::vector{1, 2, 3, 4, 5, 6};
    constexpr auto num_rows = 2;
    constexpr auto num_columns = 3;
    auto multidimensional_data = std::mdspan(values.data(), num_rows, num_columns);


    const auto block =
            MultidimensionalBlock<2>{Block{{0, 2}, dummy_owner}, Block{{1, 3}, dummy_owner}};

    const auto expected = std::vector{2, 3, 5, 6};
    EXPECT_THAT(extract_data(multidimensional_data, block), Eq(expected));
}

TEST(ExtractData, ThrowsIfBlockIsOutOfBoundsIn2D) {
    constexpr auto dummy_owner = -1;

    const auto values = std::vector{0, 1, 2, 3, 4, 5};
    constexpr auto num_rows = 2;
    constexpr auto num_columns = 3;
    auto multidimensional_data = std::mdspan(values.data(), num_rows, num_columns);


    const auto out_of_bounds_block_rows = MultidimensionalBlock<2>{
            Block{{0, num_rows + 1}, dummy_owner}, Block{{1, 3}, dummy_owner}};
    const auto out_of_bounds_block_columns = MultidimensionalBlock<2>{
            Block{{0, 2}, dummy_owner}, Block{{1, num_columns + 1}, dummy_owner}};

    EXPECT_THROW(auto _ = extract_data(multidimensional_data, out_of_bounds_block_rows),
                 std::out_of_range);
    EXPECT_THROW(auto _ = extract_data(multidimensional_data, out_of_bounds_block_columns),
                 std::out_of_range);
}

TEST(AppendData, AppendsTheDataOfABlockIn1D) {
    constexpr auto dummy_owner = -1;
    const auto data = std::vector{0, 1, 2, 3, 4, 5};
    auto destination = std::vector{-1};

    append_data(std::mdspan{data.data(), 6}, MultidimensionalBlock<1>{Block{{2, 5}, dummy_owner}},
                destination);

    EXPECT_THAT(destination, Eq(std::vector{-1, 2, 3, 4}));
}

TEST(AppendData, AppendsTheDataOfABlockRowByRowIn2D) {
    constexpr auto dummy_owner = -1;
    // 0 1 2
    // 3 4 5
    // 6 7 8
    const auto data = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8};
    auto destination = std::vector{-1};

    append_data(std::mdspan{data.data(), 3, 3},
                MultidimensionalBlock<2>{Block{{1, 3}, dummy_owner}, Block{{0, 2}, dummy_owner}},
                destination);

    EXPECT_THAT(destination, Eq(std::vector{-1, 3, 4, 6, 7}));
}

TEST(AppendData, AppendsTheDataOfABlockRowByRowIn3D) {
    constexpr auto dummy_owner = -1;
    // A 2x2x3 array with the values 0 to 11
    auto data = std::vector<int>(12);
    std::ranges::iota(data, 0);
    auto destination = std::vector<int>{};

    append_data(std::mdspan{std::as_const(data).data(), 2, 2, 3},
                MultidimensionalBlock<3>{Block{{0, 2}, dummy_owner}, Block{{1, 2}, dummy_owner},
                                         Block{{1, 3}, dummy_owner}},
                destination);

    EXPECT_THAT(destination, Eq(std::vector{4, 5, 10, 11}));
}

TEST(AppendData, AppendsNothingForAnEmptyBlock) {
    constexpr auto dummy_owner = -1;
    const auto data = std::vector{0, 1, 2, 3};
    auto destination = std::vector{-1};

    append_data(std::mdspan{data.data(), 2, 2},
                MultidimensionalBlock<2>{Block{{0, 2}, dummy_owner}, Block{{1, 1}, dummy_owner}},
                destination);

    EXPECT_THAT(destination, Eq(std::vector{-1}));
}

TEST(AppendData, ThrowsIfTheBlockIsOutOfBounds) {
    constexpr auto dummy_owner = -1;
    const auto data = std::vector{0, 1, 2, 3};
    auto destination = std::vector<int>{};

    EXPECT_THROW(append_data(std::mdspan{data.data(), 2, 2},
                             MultidimensionalBlock<2>{Block{{1, 3}, dummy_owner},
                                                      Block{{0, 2}, dummy_owner}},
                             destination),
                 std::out_of_range);
}

TEST(ExtractData, ReturnsTheDataContainedInMultidimensionalBlockRangeIn3D) {
    constexpr auto dummy_owner = -1;
    auto data = std::vector<int>(12);
    std::ranges::iota(data, 0);

    const auto values = extract_data(std::mdspan{std::as_const(data).data(), 2, 2, 3},
                                     MultidimensionalBlock<3>{Block{{1, 2}, dummy_owner},
                                                              Block{{0, 2}, dummy_owner},
                                                              Block{{0, 2}, dummy_owner}});

    EXPECT_THAT(values, Eq(std::vector{6, 7, 9, 10}));
}

TEST(CopyData, CopiesDataToMultidimensionalBlockRangeIn1D) {
    constexpr auto dummy_owner = -1;

    const auto values = std::vector{0, 1, 2, 3, 4, 5};

    const auto block = MultidimensionalBlock<1>{Block{{2, 5}, dummy_owner}};
    auto destiny = std::vector<int>(values.size(), -1);


    auto destiny_mdspan = std::mdspan(destiny.data(), 6);

    copy_data(std::span{values}, destiny_mdspan, block);
    EXPECT_THAT(destiny, Eq(std::vector{-1, -1, 0, 1, 2, -1}));
}

TEST(CopyData, CopiesDataToMultidimensionalBlockRangeIn2D) {
    constexpr auto dummy_owner = -1;

    const auto values = std::vector{0, 1, 2, 3, 4, 5};

    // Copy the first two values into the first column of destiny
    const auto block =
            MultidimensionalBlock<2>{Block{{0, 2}, dummy_owner}, Block{{0, 1}, dummy_owner}};
    auto destiny = std::vector<int>(values.size(), -1);

    constexpr auto num_rows = 2;
    constexpr auto num_columns = 3;
    auto destiny_mdspan = std::mdspan(destiny.data(), num_rows, num_columns);

    copy_data(std::span{values}, destiny_mdspan, block);
    EXPECT_THAT(destiny, Eq(std::vector{0, -1, -1, 1, -1, -1}));
}

TEST(CopyBlock, CopiesABlockIntoAnotherPlaceIn1D) {
    constexpr auto dummy_owner = -1;

    const auto origin = std::vector{0, 1, 2, 3, 4, 5};
    auto destiny = std::vector<int>(4, -1);

    copy_block(std::mdspan{origin.data(), 6}, MultidimensionalBlock<1>{Block{{3, 5}, dummy_owner}},
               std::mdspan{destiny.data(), 4},
               MultidimensionalBlock<1>{Block{{1, 3}, dummy_owner}});

    EXPECT_THAT(destiny, Eq(std::vector{-1, 3, 4, -1}));
}

TEST(CopyBlock, CopiesABlockIntoAnotherPlaceIn2D) {
    constexpr auto dummy_owner = -1;

    // 0 1 2
    // 3 4 5
    // 6 7 8
    const auto origin = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8};
    const auto origin_block =
            MultidimensionalBlock<2>{Block{{1, 3}, dummy_owner}, Block{{1, 3}, dummy_owner}};

    // Into the top-left corner of a 2x4 destiny
    auto destiny = std::vector<int>(8, -1);
    const auto destiny_block =
            MultidimensionalBlock<2>{Block{{0, 2}, dummy_owner}, Block{{0, 2}, dummy_owner}};

    copy_block(std::mdspan{origin.data(), 3, 3}, origin_block, std::mdspan{destiny.data(), 2, 4},
               destiny_block);

    EXPECT_THAT(destiny, Eq(std::vector{4, 5, -1, -1, 7, 8, -1, -1}));
}

TEST(CopyBlock, CopiesABlockIntoAnotherPlaceIn3D) {
    constexpr auto dummy_owner = -1;

    // A 2x2x2 cube with the values 0 to 7
    const auto origin = std::vector{0, 1, 2, 3, 4, 5, 6, 7};
    // The second layer, second column: 5 and 7
    const auto origin_block = MultidimensionalBlock<3>{
            Block{{1, 2}, dummy_owner}, Block{{0, 2}, dummy_owner}, Block{{1, 2}, dummy_owner}};

    // Into the first column of a 1x2x3 destiny
    auto destiny = std::vector<int>(6, -1);
    const auto destiny_block = MultidimensionalBlock<3>{
            Block{{0, 1}, dummy_owner}, Block{{0, 2}, dummy_owner}, Block{{0, 1}, dummy_owner}};

    copy_block(std::mdspan{origin.data(), 2, 2, 2}, origin_block,
               std::mdspan{destiny.data(), 1, 2, 3}, destiny_block);

    EXPECT_THAT(destiny, Eq(std::vector{5, -1, -1, 7, -1, -1}));
}

TEST(CopyBlock, DoesNothingForAnEmptyBlock) {
    constexpr auto dummy_owner = -1;

    const auto origin = std::vector{0, 1, 2, 3};
    auto destiny = std::vector<int>(4, -1);
    const auto empty_block =
            MultidimensionalBlock<2>{Block{{0, 2}, dummy_owner}, Block{{1, 1}, dummy_owner}};

    copy_block(std::mdspan{origin.data(), 2, 2}, empty_block, std::mdspan{destiny.data(), 2, 2},
               empty_block);

    EXPECT_THAT(destiny, Eq(std::vector{-1, -1, -1, -1}));
}

TEST(CopyBlock, ThrowsIfTheBlocksHaveDifferentDimensions) {
    constexpr auto dummy_owner = -1;

    const auto origin = std::vector{0, 1, 2, 3};
    auto destiny = std::vector<int>(4, -1);

    EXPECT_THROW(copy_block(std::mdspan{origin.data(), 4},
                            MultidimensionalBlock<1>{Block{{0, 2}, dummy_owner}},
                            std::mdspan{destiny.data(), 4},
                            MultidimensionalBlock<1>{Block{{0, 3}, dummy_owner}}),
                 std::invalid_argument);
}

TEST(CopyBlock, ThrowsIfTheOriginBlockIsOutOfBounds) {
    constexpr auto dummy_owner = -1;

    const auto origin = std::vector{0, 1, 2, 3};
    auto destiny = std::vector<int>(4, -1);

    EXPECT_THROW(copy_block(std::mdspan{origin.data(), 4},
                            MultidimensionalBlock<1>{Block{{3, 5}, dummy_owner}},
                            std::mdspan{destiny.data(), 4},
                            MultidimensionalBlock<1>{Block{{0, 2}, dummy_owner}}),
                 std::out_of_range);
}

TEST(GetNumElementsPerProcessor, ReturnsNumberOfElementsBasedOnMultidimensionalBlocks) {
    const auto processor_grid = ProcessorGrid{1, 2};

    const auto multiblock_0 = MultidimensionalBlock<2>{Block{{0, 2}, 0}, Block{{2, 4}, 0}};
    const auto multiblock_1 = MultidimensionalBlock<2>{Block{{4, 6}, 0}, Block{{6, 8}, 1}};

    const auto blocks = std::vector{multiblock_0, multiblock_1, multiblock_0};
    const auto expected_num_elements_0 = 2 * get_num_elements(multiblock_0);
    const auto expected_num_elements_1 = get_num_elements(multiblock_1);

    const auto expected =
            std::map{std::pair{0, expected_num_elements_0}, std::pair{1, expected_num_elements_1}};
    EXPECT_THAT(get_num_elements_per_processor(blocks, processor_grid), Eq(expected));
}

TEST(GroupByProcessor, ReturnsA1DLayoutOfTheData) {
    const auto processor_grid = ProcessorGrid{1, 2};

    const auto multiblock_0 = MultidimensionalBlock<2>{Block{{0, 2}, 0}, Block{{2, 4}, 0}};
    const auto multiblock_1 = MultidimensionalBlock<2>{Block{{4, 6}, 0}, Block{{6, 8}, 1}};

    const auto blocks = std::vector{multiblock_0, multiblock_1, multiblock_0};
    const auto expected_num_elements_0 = 2 * get_num_elements(multiblock_0);
    const auto expected_num_elements_1 = get_num_elements(multiblock_1);

    const auto expected_first_block = Block{{0, expected_num_elements_0}, 0};
    const auto expected_second_block =
            Block{{expected_num_elements_0, expected_num_elements_0 + expected_num_elements_1}, 1};

    EXPECT_THAT(group_by_processor(blocks, processor_grid),
                Eq(std::vector{expected_first_block, expected_second_block}));
}