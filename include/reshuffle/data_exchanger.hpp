#ifndef RESHUFFLE_DATA_EXCHANGER_HPP
#define RESHUFFLE_DATA_EXCHANGER_HPP

#include "block_overlay.hpp"
#include "cartesian_product.hpp"
#include "concepts.hpp"
#include "grid_layout.hpp"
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

    // The blocks this rank sends (owners relative to the final grid) and receives (owners relative to the initial
    // grid), in the order of the cartesian product of the grids (the last dimension the fastest). They are computed
    // only from the blocks that this rank owns in each grid: the work does not depend on the total number of blocks,
    // only on this rank's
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

    namespace detail {
        // The blocks of the overlays, with the owner that get_owner picks (origin or target)
        template<typename GetOwner>
        [[nodiscard]] auto to_blocks(const std::vector<BlockOverlay> &overlays, GetOwner get_owner)
                -> std::vector<Block> {
            auto blocks = std::vector<Block>{};
            blocks.reserve(overlays.size());
            for (const auto &overlay: overlays) {
                blocks.emplace_back(overlay.interval, get_owner(overlay));
            }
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
        // overlays to receive, with the final grid. The blocks are kept per dimension until the end: the owners of
        // those to send are relative to the final grid, those of the blocks to receive to the initial grid
        auto send_blocks = std::array<std::vector<Block>, N>{};
        auto receive_blocks = std::array<std::vector<Block>, N>{};
        for (std::size_t dim = 0; dim < N; ++dim) {
            const auto &initial_blocks = initial_grid_layout.get_blocks()[dim];
            const auto &final_blocks = final_grid_layout.get_blocks()[dim];
            check_bounds(initial_blocks, final_blocks);

            // dim < N, so get_blocks_owned_by cannot fail here
            const auto send_overlays = get_blocks_overlay_of_origin(
                    initial_grid_layout.get_blocks_owned_by(dim, rank_initial_grid[dim]).value(),
                    final_blocks);
            const auto receive_overlays = get_blocks_overlay_of_target(
                    initial_blocks,
                    final_grid_layout.get_blocks_owned_by(dim, rank_final_grid[dim]).value());

            send_blocks[dim] = detail::to_blocks(
                    send_overlays, [](const BlockOverlay &overlay) { return overlay.id_target; });
            receive_blocks[dim] =
                    detail::to_blocks(receive_overlays, [](const BlockOverlay &overlay) {
                        return overlay.id_origin;
                    });
        }

        switch (interval_type) {
            case IntervalType::LOCAL:
                // The blocks of each dimension are disjoint and in order, so making each dimension contiguous and
                // then taking the product gives the same as making the multidimensional blocks contiguous, without
                // splitting them up again
                for (std::size_t dim = 0; dim < N; ++dim) {
                    send_blocks[dim] = make_contiguous(send_blocks[dim]);
                    receive_blocks[dim] = make_contiguous(receive_blocks[dim]);
                }
                return {get_cartesian_product(send_blocks), get_cartesian_product(receive_blocks)};
            case IntervalType::GLOBAL:
                return {get_cartesian_product(send_blocks), get_cartesian_product(receive_blocks)};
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
