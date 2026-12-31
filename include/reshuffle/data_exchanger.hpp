#ifndef RESHUFFLE_DATA_EXCHANGER_HPP
#define RESHUFFLE_DATA_EXCHANGER_HPP

#include "block_overlay.hpp"
#include "cartesian_product.hpp"
#include "concepts.hpp"
#include "grid_layout.hpp"
#include "grid_overlay.hpp"
#include "mpi_comm_utils.hpp"
#include "multidimensional_block.hpp"
#include "rank_information.hpp"

#include <array>
#include <stdexcept>
#include <utility>
#include <vector>

namespace reshuffle::internal {
    template<concepts::Exchangeable T, std::size_t N>
    class DataExchanger {
    public:
        virtual ~DataExchanger() = default;

        [[nodiscard]] virtual auto exchange() const -> std::pair<std::vector<T>, Dimensions<N>> = 0;
    };

    template<std::size_t N>
    struct SendReceiveBlocks {
        std::vector<MultidimensionalBlock<N>> send_blocks;
        std::vector<MultidimensionalBlock<N>> receive_blocks;
    };

    enum class IntervalType { LOCAL, GLOBAL };

    template<std::size_t N>
    [[nodiscard]] auto get_send_and_receive_blocks(const GridOverlay<N> &grid_overlay,
                                                   const Coordinates<N> &rank_initial_grid,
                                                   const Coordinates<N> &rank_final_grid,
                                                   IntervalType interval_type)
            -> SendReceiveBlocks<N>;

    template<std::size_t N>
    [[nodiscard]] auto get_send_and_receive_blocks(const GridOverlay<N> &grid_overlay,
                                                   const RankInformation<N> &rank_information,
                                                   IntervalType interval_type)
            -> SendReceiveBlocks<N>;

    // The same blocks, in the same order, as the overloads that take a GridOverlay, but computed only from the blocks
    // that this rank owns in each grid: the work does not depend on the total number of blocks, only on this rank's
    template<std::size_t N>
    [[nodiscard]] auto get_send_and_receive_blocks(const GridLayout<N> &initial_grid_layout,
                                                   const GridLayout<N> &final_grid_layout,
                                                   const Coordinates<N> &rank_initial_grid,
                                                   const Coordinates<N> &rank_final_grid,
                                                   IntervalType interval_type)
            -> SendReceiveBlocks<N>;

    template<std::size_t N>
    [[nodiscard]] auto get_send_and_receive_blocks(const GridLayout<N> &initial_grid_layout,
                                                   const GridLayout<N> &final_grid_layout,
                                                   const RankInformation<N> &rank_information,
                                                   IntervalType interval_type)
            -> SendReceiveBlocks<N>;

    template<std::size_t N>
    auto get_send_and_receive_blocks(const GridOverlay<N> &grid_overlay,
                                     const Coordinates<N> &rank_initial_grid,
                                     const Coordinates<N> &rank_final_grid,
                                     const IntervalType interval_type) -> SendReceiveBlocks<N> {
        PROFILE_SCOPE_NAMED("get_send_and_receive_blocks");

        auto send_blocks = std::vector<MultidimensionalBlock<N>>{};
        auto receive_blocks = std::vector<MultidimensionalBlock<N>>{};

        grid_overlay.for_each_overlay([&](const MultidimensionalOverlay<N> &overlay) {
            const auto owner_initial_grid = get_coordinates_origin(overlay);
            const auto owner_final_grid = get_coordinates_target(overlay);
            // The owners in the send_blocks are relative to the final grid
            if (owner_initial_grid == rank_initial_grid) {
                send_blocks.emplace_back(get_multidimensional_block_target(overlay));
            }

            // The owners in the receive_blocks are relative to the initial grid
            if (owner_final_grid == rank_final_grid) {
                receive_blocks.emplace_back(get_multidimensional_block_origin(overlay));
            }
        });

        switch (interval_type) {
            case IntervalType::LOCAL:
                return {make_contiguous(send_blocks), make_contiguous(receive_blocks)};
            case IntervalType::GLOBAL:
                return {std::move(send_blocks), std::move(receive_blocks)};
        }

        throw std::runtime_error("Invalid interval type");
    }

    template<std::size_t N>
    [[nodiscard]] auto get_send_and_receive_blocks(const GridOverlay<N> &grid_overlay,
                                                   const RankInformation<N> &rank_information,
                                                   IntervalType interval_type)
            -> SendReceiveBlocks<N> {
        return get_send_and_receive_blocks(
                grid_overlay, rank_information.get_initial_rank_coordinates(),
                rank_information.get_final_rank_coordinates(), interval_type);
    }

    namespace detail {
        template<std::size_t N, typename ToBlock>
        [[nodiscard]] auto to_multidimensional_blocks(
                const std::array<std::vector<BlockOverlay>, N> &overlays_per_dimension,
                ToBlock to_block) -> std::vector<MultidimensionalBlock<N>> {
            const auto overlays = get_cartesian_product(overlays_per_dimension);
            auto blocks = std::vector<MultidimensionalBlock<N>>{};
            blocks.reserve(overlays.size());
            for (const auto &overlay: overlays) { blocks.emplace_back(to_block(overlay)); }
            return blocks;
        }
    }// namespace detail

    template<std::size_t N>
    auto get_send_and_receive_blocks(const GridLayout<N> &initial_grid_layout,
                                     const GridLayout<N> &final_grid_layout,
                                     const Coordinates<N> &rank_initial_grid,
                                     const Coordinates<N> &rank_final_grid,
                                     const IntervalType interval_type) -> SendReceiveBlocks<N> {
        PROFILE_SCOPE_NAMED("get_send_and_receive_blocks");

        // A multidimensional overlay is sent by this rank if its owner in the initial grid is this rank, i.e., if in
        // every dimension the owner of its 1D overlay is this rank's coordinate. So the overlays to send are the
        // cartesian product of, in each dimension, the overlays of the blocks this rank owns there. Each of these is
        // in the order of the grid, so the product is in the same order as the full one, filtered. The same for the
        // overlays to receive, with the final grid
        auto send_overlays = std::array<std::vector<BlockOverlay>, N>{};
        auto receive_overlays = std::array<std::vector<BlockOverlay>, N>{};
        for (std::size_t dim = 0; dim < N; ++dim) {
            const auto &initial_blocks = initial_grid_layout.get_blocks()[dim];
            const auto &final_blocks = final_grid_layout.get_blocks()[dim];
            check_bounds(initial_blocks, final_blocks);

            // dim < N, so get_blocks_owned_by cannot fail here
            send_overlays[dim] = get_blocks_overlay_of_origin(
                    initial_grid_layout.get_blocks_owned_by(dim, rank_initial_grid[dim]).value(),
                    final_blocks);
            receive_overlays[dim] = get_blocks_overlay_of_target(
                    initial_blocks,
                    final_grid_layout.get_blocks_owned_by(dim, rank_final_grid[dim]).value());
        }

        // The owners in the send_blocks are relative to the final grid
        auto send_blocks =
                detail::to_multidimensional_blocks(send_overlays, [](const auto &overlay) {
                    return get_multidimensional_block_target(overlay);
                });
        // The owners in the receive_blocks are relative to the initial grid
        auto receive_blocks =
                detail::to_multidimensional_blocks(receive_overlays, [](const auto &overlay) {
                    return get_multidimensional_block_origin(overlay);
                });

        switch (interval_type) {
            case IntervalType::LOCAL:
                return {make_contiguous(send_blocks), make_contiguous(receive_blocks)};
            case IntervalType::GLOBAL:
                return {std::move(send_blocks), std::move(receive_blocks)};
        }

        throw std::runtime_error("Invalid interval type");
    }

    template<std::size_t N>
    auto get_send_and_receive_blocks(const GridLayout<N> &initial_grid_layout,
                                     const GridLayout<N> &final_grid_layout,
                                     const RankInformation<N> &rank_information,
                                     const IntervalType interval_type) -> SendReceiveBlocks<N> {
        return get_send_and_receive_blocks(initial_grid_layout, final_grid_layout,
                                           rank_information.get_initial_rank_coordinates(),
                                           rank_information.get_final_rank_coordinates(),
                                           interval_type);
    }
}// namespace reshuffle::internal

#endif//RESHUFFLE_DATA_EXCHANGER_HPP
