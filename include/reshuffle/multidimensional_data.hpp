#ifndef MULTIDIMENSIONAL_DATA_HPP
#define MULTIDIMENSIONAL_DATA_HPP

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

#include "mdspan.hpp"
#include "multidimensional_block.hpp"
#include "processor_grid.hpp"
#include "profiler.hpp"

namespace reshuffle::internal {
    template<typename T, typename Extents>
    [[nodiscard]] auto get_1D_data(std::mdspan<const T, Extents> data) -> std::vector<T> {
        return std::vector<T>(data.data_handle(), data.data_handle() + data.size());
    }

    template<typename T, typename Extents>
    auto check_bounds(std::mdspan<const T, Extents> data,
                      const MultidimensionalBlock<Extents::rank()> &block) -> void {
        constexpr auto N = Extents::rank();

        for (std::size_t dim = 0; dim < N; ++dim) {
            const auto start = block[dim].get_interval().get_left_bound();
            const auto finish = start + block[dim].get_interval().get_length();
            if (start < 0 or std::cmp_greater_equal(start, data.extent(dim)) or
                std::cmp_greater(finish, data.extent(dim))) {
                throw std::out_of_range("[check_bounds] Block is out of bounds");
            }
        }
    }

    // Appends the values of the block to the end of destination, row by row, without going through a buffer.
    // Reserving room in destination beforehand avoids reallocations
    template<typename T, typename Extents>
    auto append_data(std::mdspan<const T, Extents> data,
                     const MultidimensionalBlock<Extents::rank()> &block,
                     std::vector<T> &destination) -> void
        requires(Extents::rank() >= 1 and Extents::rank() <= 3)
    {
        PROFILE_SCOPE_NAMED("append_data");
        constexpr auto N = Extents::rank();
        check_bounds(data, block);

        // The last dimension is contiguous in memory (layout_right): copy whole rows
        const auto &row = block[N - 1].get_interval();
        const auto append_row = [&destination, &row](const T *row_start) {
            destination.insert(destination.end(), row_start, row_start + row.get_length());
        };

        if constexpr (N == 1) {
            append_row(data.data_handle() + row.get_left_bound());
        } else if constexpr (N == 2) {
            for (const auto i: block[0].get_interval()) {
                append_row(&data[i, row.get_left_bound()]);
            }
        } else {
            for (const auto i: block[0].get_interval()) {
                for (const auto j: block[1].get_interval()) {
                    append_row(&data[i, j, row.get_left_bound()]);
                }
            }
        }
    }

    template<typename T, typename Extents>
    [[nodiscard]] auto extract_data(std::mdspan<const T, Extents> data,
                                    const MultidimensionalBlock<Extents::rank()> &block)
            -> std::span<const T>
        requires(Extents::rank() == 1)
    {
        PROFILE_SCOPE_NAMED("extract_data");

        const auto start = block[0].get_interval().get_left_bound();
        const auto finish = start + block[0].get_interval().get_length();

        check_bounds(data, block);

        return {data.data_handle() + start, data.data_handle() + finish};
    }

    template<typename T, typename Extents>
    [[nodiscard]] auto extract_data(std::mdspan<const T, Extents> data,
                                    const MultidimensionalBlock<Extents::rank()> &block)
            -> std::vector<T>
        requires(Extents::rank() == 2)
    {
        PROFILE_SCOPE_NAMED("extract_data");

        auto values = std::vector<T>{};
        values.reserve(get_num_elements(block));
        append_data(data, block, values);

        return values;
    }

    template<typename T, typename Extents>
    [[nodiscard]] auto extract_data(std::mdspan<const T, Extents> data,
                                    const MultidimensionalBlock<Extents::rank()> &block)
            -> std::vector<T>
        requires(Extents::rank() == 3)
    {
        PROFILE_SCOPE_NAMED("extract_data");

        auto values = std::vector<T>{};
        values.reserve(get_num_elements(block));
        append_data(data, block, values);

        return values;
    }

    template<typename T, typename Extents>
    auto copy_data(std::span<const T> origin, std::mdspan<T, Extents> destiny,
                   const MultidimensionalBlock<Extents::rank()> &local_block) -> void
        requires(Extents::rank() == 1)
    {
        PROFILE_SCOPE_NAMED("copy_data");
        const auto num_values_in_block = local_block[0].get_num_elements();
        const auto start_local = local_block[0].get_interval().get_left_bound();

        std::copy(origin.begin(), origin.begin() + num_values_in_block,
                  destiny.data_handle() + start_local);
    }

    template<typename T, typename Extents>
    auto copy_data(std::span<const T> origin, std::mdspan<T, Extents> destiny,
                   const MultidimensionalBlock<Extents::rank()> &local_block) -> void
        requires(Extents::rank() == 2)
    {
        PROFILE_SCOPE_NAMED("copy_data");
        // The last dimension is contiguous in memory (layout_right): copy whole rows
        const auto &columns = local_block[1].get_interval();
        if (columns.get_length() == 0) { return; }
        auto next_row = origin.begin();
        for (const auto i: local_block[0].get_interval()) {
            std::copy_n(next_row, columns.get_length(), &destiny[i, columns.get_left_bound()]);
            next_row += columns.get_length();
        }
    }

    template<typename T, typename Extents>
    auto copy_data(std::span<const T> origin, std::mdspan<T, Extents> destiny,
                   const MultidimensionalBlock<Extents::rank()> &local_block) -> void
        requires(Extents::rank() == 3)
    {
        PROFILE_SCOPE_NAMED("copy_data");
        // The last dimension is contiguous in memory (layout_right): copy whole rows
        const auto &depth = local_block[2].get_interval();
        if (depth.get_length() == 0) { return; }
        auto next_row = origin.begin();
        for (const auto i: local_block[0].get_interval()) {
            for (const auto j: local_block[1].get_interval()) {
                std::copy_n(next_row, depth.get_length(), &destiny[i, j, depth.get_left_bound()]);
                next_row += depth.get_length();
            }
        }
    }

    // Copies the values of origin_block in origin into destiny_block in destiny, without going through a buffer. Both
    // blocks must have the same dimensions
    template<typename T, typename Extents>
    auto copy_block(std::mdspan<const T, Extents> origin,
                    const MultidimensionalBlock<Extents::rank()> &origin_block,
                    std::mdspan<T, Extents> destiny,
                    const MultidimensionalBlock<Extents::rank()> &destiny_block) -> void
        requires(Extents::rank() >= 1 and Extents::rank() <= 3)
    {
        PROFILE_SCOPE_NAMED("copy_block");
        constexpr auto N = Extents::rank();

        if (get_dimensions(origin_block) != get_dimensions(destiny_block)) {
            throw std::invalid_argument("[copy_block] The blocks must have the same dimensions");
        }

        // The last dimension is contiguous in memory (layout_right): copy whole rows
        const auto row_length = origin_block[N - 1].get_interval().get_length();
        if (row_length == 0) { return; }
        check_bounds(origin, origin_block);

        const auto origin_row_start = origin_block[N - 1].get_interval().get_left_bound();
        const auto destiny_row_start = destiny_block[N - 1].get_interval().get_left_bound();

        if constexpr (N == 1) {
            std::copy_n(origin.data_handle() + origin_row_start, row_length,
                        destiny.data_handle() + destiny_row_start);
        } else if constexpr (N == 2) {
            auto destiny_i = destiny_block[0].get_interval().get_left_bound();
            for (const auto i: origin_block[0].get_interval()) {
                std::copy_n(&origin[i, origin_row_start], row_length,
                            &destiny[destiny_i, destiny_row_start]);
                ++destiny_i;
            }
        } else {
            auto destiny_i = destiny_block[0].get_interval().get_left_bound();
            for (const auto i: origin_block[0].get_interval()) {
                auto destiny_j = destiny_block[1].get_interval().get_left_bound();
                for (const auto j: origin_block[1].get_interval()) {
                    std::copy_n(&origin[i, j, origin_row_start], row_length,
                                &destiny[destiny_i, destiny_j, destiny_row_start]);
                    ++destiny_j;
                }
                ++destiny_i;
            }
        }
    }

    template<std::size_t N>
    [[nodiscard]] auto
    get_num_elements_per_processor(const std::vector<MultidimensionalBlock<N>> &blocks,
                                   const ProcessorGrid<N> &processor_grid)
            -> std::map<RankId, int> {
        PROFILE_SCOPE_NAMED("get_num_elements_per_processor");

        auto num_elements_per_process = std::map<RankId, int>{};

        for (const auto &block: blocks) {
            const auto owner_coordinates = get_owner_coordinates(block);
            const auto owner = processor_grid.get_processor_id(owner_coordinates);
            const auto num_elements = get_num_elements(block);
            num_elements_per_process[owner] += num_elements;
        }

        return num_elements_per_process;
    }

    template<std::size_t N>
    [[nodiscard]] auto group_by_processor(const std::vector<MultidimensionalBlock<N>> &blocks,
                                          const ProcessorGrid<N> &processor_grid)
            -> std::vector<Block> {
        PROFILE_SCOPE_NAMED("group_by_processor");

        if (blocks.empty()) { return {}; }

        const auto num_elements_per_process =
                get_num_elements_per_processor(blocks, processor_grid);
        auto blocks_grouped_by_owner = std::vector<Block>{};

        const auto [first_rank, first_length] = *num_elements_per_process.begin();
        blocks_grouped_by_owner.emplace_back(Block{{0, first_length}, first_rank});

        for (const auto &[rank, num_elements]: num_elements_per_process | std::views::drop(1)) {
            const auto last_inserted_block = blocks_grouped_by_owner.back();
            blocks_grouped_by_owner.emplace_back(
                    Block{{last_inserted_block.get_interval().get_right_bound(),
                           last_inserted_block.get_interval().get_right_bound() + num_elements},
                          rank});
        }

        return blocks_grouped_by_owner;
    }

}// namespace reshuffle::internal

#endif//MULTIDIMENSIONAL_DATA_HPP
