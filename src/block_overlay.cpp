#include "reshuffle/block_overlay.hpp"

#include <algorithm>
#include <format>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace reshuffle::internal {

    namespace {
        // Calls emit(own_block, other_block) for each own block and each of the other blocks that overlaps it, in the
        // order of the blocks. other_blocks must be sorted and contiguous, so that the first one that overlaps an own
        // block can be found with a binary search, and the rest follow it
        template<typename Emit>
        auto for_each_overlapping(const std::span<const Block> own_blocks,
                                  const std::vector<Block> &other_blocks, Emit emit) -> void {
            for (const auto &own_block: own_blocks) {
                const auto &own_interval = own_block.get_interval();
                // The first other block that ends after the own block starts
                auto other = std::ranges::partition_point(
                        other_blocks, [&own_interval](const Block &other_block) {
                            return other_block.get_interval().get_right_bound() <=
                                   own_interval.get_left_bound();
                        });
                for (; other != other_blocks.end() and
                       other->get_interval().get_left_bound() < own_interval.get_right_bound();
                     ++other) {
                    emit(own_block, *other);
                }
            }
        }
    }// namespace

    auto get_blocks_overlay(const Block &origin, const Block &target)
            -> std::optional<BlockOverlay> {
        if (const auto interval_overlay = origin.get_interval().get_overlay(target.get_interval());
            interval_overlay.has_value()) {
            return BlockOverlay{.interval = interval_overlay.value(),
                                .id_origin = origin.get_owner(),
                                .id_target = target.get_owner()};
        }
        return std::nullopt;
    }

    auto get_blocks_overlay(const std::vector<Block> &origin_blocks,
                            const std::vector<Block> &target_blocks) -> std::vector<BlockOverlay> {
        check_bounds(origin_blocks, target_blocks);

        auto result = std::vector<BlockOverlay>{};

        int pos_target_grid{};
        for (const auto &origin_block: origin_blocks) {
            auto overlay = get_blocks_overlay(origin_block, target_blocks[pos_target_grid]);
            while (overlay.has_value()) {
                result.push_back(overlay.value());
                pos_target_grid++;
                if (std::cmp_equal(pos_target_grid, target_blocks.size())) {
                    pos_target_grid--;
                    break;
                }
                overlay = get_blocks_overlay(origin_block, target_blocks[pos_target_grid]);
            }

            const auto current_target_interval = target_blocks[pos_target_grid].get_interval();
            const auto current_overlay_interval = result.back().interval;

            const auto missed_an_overlap = current_overlay_interval.get_right_bound() <
                                           current_target_interval.get_left_bound();

            if (missed_an_overlap) { pos_target_grid--; }
        }

        return result;
    }

    auto get_blocks_overlay_of_origin(const std::span<const Block> origin_blocks,
                                      const std::vector<Block> &target_blocks)
            -> std::vector<BlockOverlay> {
        auto result = std::vector<BlockOverlay>{};
        for_each_overlapping(origin_blocks, target_blocks,
                             [&result](const Block &origin, const Block &target) {
                                 if (const auto overlay = get_blocks_overlay(origin, target)) {
                                     result.push_back(*overlay);
                                 }
                             });
        return result;
    }

    auto get_blocks_overlay_of_target(const std::vector<Block> &origin_blocks,
                                      const std::span<const Block> target_blocks)
            -> std::vector<BlockOverlay> {
        auto result = std::vector<BlockOverlay>{};
        for_each_overlapping(target_blocks, origin_blocks,
                             [&result](const Block &target, const Block &origin) {
                                 if (auto overlay = get_blocks_overlay(origin, target)) {
                                     result.push_back(*overlay);
                                 }
                             });
        return result;
    }

    auto operator<<(std::ostream &os, const BlockOverlay &block_overlay) -> std::ostream & {
        return os << "[Interval: " << block_overlay.interval
                  << ", id_origin: " << block_overlay.id_origin
                  << ", id_target: " << block_overlay.id_target << "]";
    }

    auto check_bounds(const std::vector<Block> &origin_blocks,
                      const std::vector<Block> &target_blocks) -> void {
        if (origin_blocks.front().get_interval().get_left_bound() !=
            target_blocks.front().get_interval().get_left_bound()) {
            const auto error_msg = std::format(
                    "origin_blocks does not start at same index as target_blocks: {} vs {}",
                    origin_blocks.front().get_interval().get_left_bound(),
                    target_blocks.front().get_interval().get_left_bound());
            throw std::invalid_argument(error_msg);
        }

        if (origin_blocks.back().get_interval().get_right_bound() !=
            target_blocks.back().get_interval().get_right_bound()) {
            const auto error_msg = std::format(
                    "origin_blocks does not end at same index as target_blocks: {} vs {}",
                    origin_blocks.back().get_interval().get_right_bound(),
                    target_blocks.back().get_interval().get_right_bound());
            throw std::invalid_argument(error_msg);
        }
    }
}// namespace reshuffle::internal