#ifndef GRID_LAYOUT_HPP
#define GRID_LAYOUT_HPP

#include "block.hpp"
#include "cartesian_product.hpp"
#include "coordinates.hpp"
#include "multidimensional_block.hpp"
#include "processor_grid.hpp"
#include "rank_id.hpp"
#include "utils.hpp"

#include <algorithm>
#include <expected>
#include <map>
#include <ranges>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>


namespace reshuffle {
    enum class GridLayoutError { DIMENSION_OUT_OF_RANGE };

    template<std::size_t N>
    class GridLayout {
    public:
        explicit GridLayout(std::array<std::vector<Block>, N> blocks);
        explicit GridLayout(const std::vector<MultidimensionalBlock<N>> &multidimensional_blocks);

        [[nodiscard]] auto get_blocks() const -> const std::array<std::vector<Block>, N> &;
        [[nodiscard]] auto get_block_owner(const Coordinates<N> &block_coordinates,
                                           const ProcessorGrid<N> &processor_grid) const -> RankId;
        [[nodiscard]] auto get_local_grid(RankId rank, const ProcessorGrid<N> &processor_grid) const
                -> GridLayout;
        [[nodiscard]] auto get_multidimensional_blocks() const
                -> const std::vector<MultidimensionalBlock<N>> &;
        // The blocks of dimension dim whose owner (the coordinate of the processor in that dimension) is owner, in the
        // order of get_blocks(). Empty if there are none. Fails with DIMENSION_OUT_OF_RANGE if dim >= N
        [[nodiscard]] auto get_blocks_owned_by(std::size_t dim, int owner) const
                -> std::expected<std::span<const Block>, GridLayoutError>;

        [[nodiscard]] auto operator==(const GridLayout &other) const -> bool;

    private:
        [[nodiscard]] auto get_processor_coordinates(const Coordinates<N> &block_coordinates) const
                -> Coordinates<N>;


        using BlocksPerOwner = std::map<int, std::vector<Block>>;

        [[nodiscard]] static auto group_by_owner(const std::array<std::vector<Block>, N> &blocks)
                -> std::array<BlocksPerOwner, N>;

        // Here the order matters: _multidimensional_blocks needs to be initialized before _blocks, and _blocks before
        // _blocks_per_owner.
        const std::vector<MultidimensionalBlock<N>> _multidimensional_blocks;
        const std::array<std::vector<Block>, N> _blocks;
        // For each dimension, the blocks of each owner. Lets a rank find its own blocks without going through all of
        // them (e.g. to compute only the overlays it sends or receives)
        const std::array<BlocksPerOwner, N> _blocks_per_owner;
    };

    template<std::size_t N>
    GridLayout<N>::GridLayout(std::array<std::vector<Block>, N> blocks)
        : _multidimensional_blocks(internal::get_cartesian_product(blocks)),
          _blocks(std::move(blocks)), _blocks_per_owner(group_by_owner(_blocks)) {}

    template<std::size_t N>
    GridLayout<N>::GridLayout(const std::vector<MultidimensionalBlock<N>> &multidimensional_blocks)
        : _multidimensional_blocks(multidimensional_blocks),
          _blocks(internal::to_unidimensional_blocks(multidimensional_blocks)),
          _blocks_per_owner(group_by_owner(_blocks)) {}

    template<std::size_t N>
    auto GridLayout<N>::group_by_owner(const std::array<std::vector<Block>, N> &blocks)
            -> std::array<BlocksPerOwner, N> {
        auto blocks_per_owner = std::array<BlocksPerOwner, N>{};
        for (std::size_t dim = 0; dim < N; ++dim) {
            for (const auto &block: blocks[dim]) {
                blocks_per_owner[dim][block.get_owner()].push_back(block);
            }
        }
        return blocks_per_owner;
    }

    template<std::size_t N>
    auto GridLayout<N>::get_blocks() const -> const std::array<std::vector<Block>, N> & {
        return _blocks;
    }

    template<std::size_t N>
    auto GridLayout<N>::get_block_owner(const Coordinates<N> &block_coordinates,
                                        const ProcessorGrid<N> &processor_grid) const -> RankId {
        const auto processor_coordinates = get_processor_coordinates(block_coordinates);
        return internal::map_indices(processor_coordinates, processor_grid.get_dimensions())
                .value();
    }

    template<std::size_t N>
    auto GridLayout<N>::get_local_grid(const RankId rank,
                                       const ProcessorGrid<N> &processor_grid) const -> GridLayout {

        const auto filter_fn = [rank, &processor_grid](const auto &block_tuple) {
            const auto owner_coordinates = internal::get_owner_coordinates(block_tuple);
            return processor_grid.get_processor_id(owner_coordinates) == rank;
        };

        // Create a vector to store filtered results -- vector of arrays
        auto local_blocks_view = _multidimensional_blocks | std::views::filter(filter_fn);
        const auto local_multidimensional_blocks = std::vector<MultidimensionalBlock<N>>{
                local_blocks_view.begin(), local_blocks_view.end()};

        // From now on, array of vectors
        auto local_blocks = internal::unzip(local_multidimensional_blocks);

        std::ranges::transform(local_blocks, local_blocks.begin(), [](const auto &block_vector) {
            return make_contiguous(internal::remove_duplicates(block_vector));
        });

        return GridLayout{std::move(local_blocks)};
    }

    template<std::size_t N>
    auto GridLayout<N>::get_multidimensional_blocks() const
            -> const std::vector<MultidimensionalBlock<N>> & {
        return _multidimensional_blocks;
    }

    template<std::size_t N>
    auto GridLayout<N>::get_blocks_owned_by(const std::size_t dim, const int owner) const
            -> std::expected<std::span<const Block>, GridLayoutError> {
        if (dim >= N) { return std::unexpected{GridLayoutError::DIMENSION_OUT_OF_RANGE}; }

        const auto &blocks_per_owner = _blocks_per_owner[dim];
        const auto it = blocks_per_owner.find(owner);
        if (it == blocks_per_owner.end()) { return std::span<const Block>{}; }
        return std::span<const Block>{it->second};
    }

    template<std::size_t N>
    auto GridLayout<N>::get_processor_coordinates(const Coordinates<N> &block_coordinates) const
            -> Coordinates<N> {
        auto processor_coordinates = Coordinates<N>{};
        for (std::size_t dim = 0; dim < N; ++dim) {
            if (block_coordinates[dim] < 0 or
                std::cmp_greater_equal(block_coordinates[dim], _blocks[dim].size())) {
                throw std::out_of_range("block_coordinates out of range");
            }
            processor_coordinates[dim] = _blocks[dim][block_coordinates[dim]].get_owner();
        }
        return processor_coordinates;
    }

    template<std::size_t N>
    auto GridLayout<N>::operator==(const GridLayout &other) const -> bool {
        return _multidimensional_blocks == other._multidimensional_blocks;
    }

}// namespace reshuffle

#endif//GRID_LAYOUT_HPP
