#ifndef MPI_COMM_UTILS_HPP
#define MPI_COMM_UTILS_HPP

#include <mpi.h>
#include <ranges>
#include <set>

#include "communication_package.hpp"
#include "concepts.hpp"
#include "inter_communicator.hpp"
#include "interval.hpp"
#include "mpi_utils.hpp"
#include "profiler.hpp"

namespace reshuffle::internal {

    template<std::size_t N>
    [[nodiscard]] auto
    get_number_of_receive_messages(const std::vector<MultidimensionalBlock<N>> &blocks_to_receive)
            -> int {
        PROFILE_SCOPE_NAMED("get_number_of_receive_messages");

        auto sources = std::set<Coordinates<N>>{};
        for (const auto &block: blocks_to_receive) { sources.insert(get_owner_coordinates(block)); }

        return sources.size();
    }

    // Sends that have been started but not completed. Keep this object alive until wait() returns (its destructor
    // waits too, see mpi::SendRequest)
    struct PendingSends {
        std::vector<mpi::SendRequest> requests;

        auto wait() -> void {
            for (auto &request: requests) { request.wait(); }
        }
    };

    // Starts sending to each rank its values. The rank is relative to the final communicator
    template<typename T>
        requires concepts::FundamentalType<T> || concepts::Serializable<T>
    [[nodiscard]] auto async_send(const std::map<RankId, std::vector<T>> &values_per_rank,
                                  const InterCommunicator &inter_communicator) -> PendingSends {
        auto pending_sends = PendingSends{};
        pending_sends.requests.reserve(values_per_rank.size());
        const auto comm = inter_communicator.get_inter_communicator();

        for (const auto &[rank, values]: values_per_rank) {
            const auto destiny = inter_communicator.get_inter_comm_rank(
                    rank, InterCommunicator::SelectCommunicator::FINAL_COMM);
            pending_sends.requests.push_back(mpi::async_send(std::span{values}, destiny, comm));
        }

        return pending_sends;
    }

    template<typename T, typename Extents>
    auto process_received_blocks(std::span<const T> received_values,
                                 std::mdspan<T, Extents> destination,
                                 const auto &blocks_from_source) -> void {
        auto received_values_view = received_values;

        for (const auto &block: blocks_from_source) {
            const auto num_values_in_block = get_num_elements(block);

            copy_data(received_values_view, destination, block);

            received_values_view = received_values_view | std::views::drop(num_values_in_block);
        }
    }

    template<concepts::Exchangeable T, typename Extents>
    [[nodiscard]] auto
    scatter_values(std::mdspan<const T, Extents> local_values,
                   const std::vector<MultidimensionalBlock<Extents::rank()>> &blocks_to_send,
                   const std::vector<MultidimensionalBlock<Extents::rank()>> &blocks_to_receive,
                   const ProcessorGrid<Extents::rank()> &final_processor_grid, const RankId root,
                   const InterCommunicator &inter_communicator)
            -> std::pair<std::vector<T>, Dimensions<Extents::rank()>> {
        PROFILE_SCOPE_NAMED("scatter_values");

        auto [send_buffer, intervals_to_send_per_rank] =
                get_send_package(local_values, blocks_to_send, final_processor_grid);

        auto values_per_rank = std::map<RankId, int>{};
        for (const auto &[rank, interval]: intervals_to_send_per_rank) {
            values_per_rank.emplace(rank, interval.get_length());
        }

        auto values = mpi::block_scatter(std::span{send_buffer}, values_per_rank, root,
                                         inter_communicator.get_inter_communicator());
        const auto dimensions = get_dimensions(blocks_to_receive);

        return {std::move(values), dimensions};
    }

}// namespace reshuffle::internal

#endif//MPI_COMM_UTILS_HPP
