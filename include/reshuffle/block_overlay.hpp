#ifndef RESHUFFLE_BLOCK_OVERLAY_HPP
#define RESHUFFLE_BLOCK_OVERLAY_HPP

#include "block.hpp"
#include "interval.hpp"
#include "rank_id.hpp"

#include <array>
#include <optional>
#include <ranges>
#include <span>
#include <vector>

namespace reshuffle::internal {
    struct BlockOverlay {
        Interval interval;
        RankId id_origin{INVALID_RANK_ID};
        RankId id_target{INVALID_RANK_ID};

        auto operator==(const BlockOverlay &) const -> bool = default;
    };

    auto operator<<(std::ostream &os, const BlockOverlay &block_overlay) -> std::ostream &;

    [[nodiscard]] auto get_blocks_overlay(const Block &origin, const Block &target)
            -> std::optional<BlockOverlay>;

    [[nodiscard]] auto get_blocks_overlay(const std::vector<Block> &origin_blocks,
                                          const std::vector<Block> &target_blocks)
            -> std::vector<BlockOverlay>;

    // Throws std::invalid_argument if the two grids (one dimension of each) do not start and end at the same index
    auto check_bounds(const std::vector<Block> &origin_blocks,
                      const std::vector<Block> &target_blocks) -> void;

    // The overlays of some of the blocks of the origin grid (e.g. the ones of one owner) with all the blocks of the
    // target grid. Gives the same overlays, in the same order, as keeping those of the given origin blocks in
    // get_blocks_overlay(all origin blocks, target_blocks), but only goes through the given blocks and the target
    // blocks that overlap them. Both must be sorted, and the target blocks contiguous
    [[nodiscard]] auto get_blocks_overlay_of_origin(std::span<const Block> origin_blocks,
                                                    const std::vector<Block> &target_blocks)
            -> std::vector<BlockOverlay>;

    // The same as get_blocks_overlay_of_origin, but for some of the blocks of the target grid
    [[nodiscard]] auto get_blocks_overlay_of_target(const std::vector<Block> &origin_blocks,
                                                    std::span<const Block> target_blocks)
            -> std::vector<BlockOverlay>;

    template<std::size_t N>
    [[nodiscard]] auto get_blocks_overlay(const std::array<std::vector<Block>, N> &origin_blocks,
                                          const std::array<std::vector<Block>, N> &target_blocks)
            -> std::array<std::vector<BlockOverlay>, N>;

    template<std::size_t N>
    auto get_blocks_overlay(const std::array<std::vector<Block>, N> &origin_blocks,
                            const std::array<std::vector<Block>, N> &target_blocks)
            -> std::array<std::vector<BlockOverlay>, N> {

        auto result = std::array<std::vector<BlockOverlay>, N>{};

        int i{};
        for (const auto &[origin, target]: std::views::zip(origin_blocks, target_blocks)) {
            result[i] = get_blocks_overlay(origin, target);
            i++;
        }

        return result;
    }
}// namespace reshuffle::internal

#endif//RESHUFFLE_BLOCK_OVERLAY_HPP
