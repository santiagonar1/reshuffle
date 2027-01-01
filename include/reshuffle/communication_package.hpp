#ifndef COMMUNICATION_PACKAGE_HPP
#define COMMUNICATION_PACKAGE_HPP

#include <map>
#include <vector>

#include "block.hpp"
#include "mdspan.hpp"
#include "multidimensional_block.hpp"
#include "multidimensional_data.hpp"
#include "processor_grid.hpp"
#include "profiler.hpp"

namespace reshuffle::internal {
    template<typename T>
    struct SendCommunicationPackage {
        std::vector<T> buffer;
        std::map<RankId, Interval> data_assignments;
    };

    template<typename T, typename Extents>
    auto get_send_package(std::mdspan<const T, Extents> local_data,
                          const std::vector<MultidimensionalBlock<Extents::rank()>> &send_blocks,
                          const ProcessorGrid<Extents::rank()> &final_processor_grid)
            -> SendCommunicationPackage<T> {
        PROFILE_SCOPE_NAMED("get_send_package");

        if (send_blocks.empty()) { return {std::vector<T>{}, std::map<RankId, Interval>{}}; }

        // The blocks for each destination, in the order of send_blocks
        auto blocks_per_destiny =
                std::map<RankId, std::vector<const MultidimensionalBlock<Extents::rank()> *>>{};
        for (const auto &block: send_blocks) {
            const auto destiny =
                    final_processor_grid.get_processor_id(get_owner_coordinates(block));
            blocks_per_destiny[destiny].push_back(&block);
        }

        // The buffer holds the values for each destination one after the other, in increasing order of rank. They
        // are appended, rather than written into a buffer sized up front, so that the buffer is not filled with
        // default values first, and it holds only the values that are sent
        auto send_buffer = std::vector<T>{};
        send_buffer.reserve(get_num_elements(send_blocks));
        auto data_assignments = std::map<RankId, Interval>{};
        for (const auto &[destiny, blocks]: blocks_per_destiny) {
            const auto start = static_cast<int>(send_buffer.size());
            for (const auto *block: blocks) {
                send_buffer.append_range(extract_data(local_data, *block));
            }
            data_assignments.emplace(destiny,
                                     Interval{start, static_cast<int>(send_buffer.size())});
        }

        return {std::move(send_buffer), std::move(data_assignments)};
    }
}// namespace reshuffle::internal

#endif//COMMUNICATION_PACKAGE_HPP
