#ifndef RESHUFFLE_GENERAL_DATA_EXCHANGER_HPP
#define RESHUFFLE_GENERAL_DATA_EXCHANGER_HPP

#include "concepts.hpp"
#include "context.hpp"
#include "data_exchanger.hpp"
#include "dimensions.hpp"
#include "inter_communicator.hpp"
#include "mdspan.hpp"
#include "mpi_comm_utils.hpp"
#include "rank_information.hpp"

#include <map>
#include <stdexcept>
#include <vector>

namespace reshuffle::internal {
    template<concepts::Exchangeable T, typename Extents>
    class GeneralDataExchanger final : public DataExchanger<T, Extents::rank()> {
    public:
        GeneralDataExchanger(std::mdspan<const T, Extents> local_values,
                             const Context<Extents::rank()> &initial_context,
                             const Context<Extents::rank()> &final_context);
        ~GeneralDataExchanger() override = default;

        [[nodiscard]] auto exchange() const
                -> std::pair<std::vector<T>, Dimensions<Extents::rank()>> override;

    private:
        auto
        exchange_impl(const std::vector<MultidimensionalBlock<Extents::rank()>> &blocks_to_send,
                      const std::vector<MultidimensionalBlock<Extents::rank()>> &blocks_to_receive,
                      const InterCommunicator &inter_communicator) const
                -> std::pair<std::vector<T>, Dimensions<Extents::rank()>>;

        std::mdspan<const T, Extents> _local_values;
        // References, not copies: copying a Context clones its distribution, with all the blocks of its grid layout.
        // An exchanger only lives during the shuffle that creates it, while the contexts are alive
        const Context<Extents::rank()> &_initial_context;
        const Context<Extents::rank()> &_final_context;
    };

    template<concepts::Exchangeable T, typename Extents>
    GeneralDataExchanger<T, Extents>::GeneralDataExchanger(
            std::mdspan<const T, Extents> local_values,
            const Context<Extents::rank()> &initial_context,
            const Context<Extents::rank()> &final_context)
        : _local_values(local_values), _initial_context(initial_context),
          _final_context(final_context) {}


    template<concepts::Exchangeable T, typename Extents>
    auto GeneralDataExchanger<T, Extents>::exchange() const
            -> std::pair<std::vector<T>, Dimensions<Extents::rank()>> {
        const auto inter_communicator =
                InterCommunicator(_initial_context.get_comm(), _final_context.get_comm());

        if (not mpi::belongs_to_comm(inter_communicator.get_inter_communicator())) { return {}; }

        const auto this_rank = RankInformation{
                inter_communicator, _initial_context.get_distribution().get_processor_grid(),
                _final_context.get_distribution().get_processor_grid()};

        const auto [blocks_to_send, blocks_to_receive] =
                get_send_and_receive_blocks(_initial_context.get_distribution().get_grid_layout(),
                                            _final_context.get_distribution().get_grid_layout(),
                                            this_rank, IntervalType::LOCAL);

        return exchange_impl(blocks_to_send, blocks_to_receive, inter_communicator);
    }

    template<concepts::Exchangeable T, typename Extents>
    auto GeneralDataExchanger<T, Extents>::exchange_impl(
            const std::vector<MultidimensionalBlock<Extents::rank()>> &blocks_to_send,
            const std::vector<MultidimensionalBlock<Extents::rank()>> &blocks_to_receive,
            const InterCommunicator &inter_communicator) const
            -> std::pair<std::vector<T>, Dimensions<Extents::rank()>> {
        PROFILE_SCOPE_NAMED("exchange_values");

        const auto initial_processor_grid =
                _initial_context.get_distribution().get_processor_grid();
        const auto final_processor_grid = _final_context.get_distribution().get_processor_grid();

        const auto dimensions = get_dimensions(blocks_to_receive);

        const auto inter_comm_rank =
                mpi::get_rank_id(inter_communicator.get_inter_communicator()).value();
        const auto rank_final_comm =
                inter_communicator.get_final_comm_rank().value_or(INVALID_RANK_ID);

        auto blocks_to_receive_per_source =
                std::map<RankId, std::vector<MultidimensionalBlock<Extents::rank()>>>{};
        for (const auto &block: blocks_to_receive) {
            const auto source =
                    initial_processor_grid.get_processor_id(get_owner_coordinates(block));
            blocks_to_receive_per_source[source].push_back(block);
        }

        const auto blocks_from = [&blocks_to_receive_per_source,
                                  &inter_communicator](const RankId source_inter_comm)
                -> const std::vector<MultidimensionalBlock<Extents::rank()>> & {
            static const auto no_blocks = std::vector<MultidimensionalBlock<Extents::rank()>>{};
            const auto source = inter_communicator.get_initial_comm_rank(source_inter_comm);
            if (not source.has_value()) { return no_blocks; }
            const auto it = blocks_to_receive_per_source.find(source.value());
            return it == blocks_to_receive_per_source.end() ? no_blocks : it->second;
        };

        const auto num_new_local_values = get_num_elements(blocks_to_receive);
        auto new_local_values = std::vector<T>(num_new_local_values);
        const auto new_local_values_view = std::mdspan(new_local_values.data(), dimensions);

        // A buffer for each other rank that this rank sends values to, with room for all of them
        auto destinies = std::vector<RankId>{};
        destinies.reserve(blocks_to_send.size());
        auto num_values_per_destiny = std::map<RankId, int>{};
        for (const auto &block: blocks_to_send) {
            const auto destiny =
                    final_processor_grid.get_processor_id(get_owner_coordinates(block));
            destinies.push_back(destiny);
            if (destiny != rank_final_comm) {
                num_values_per_destiny[destiny] += get_num_elements(block);
            }
        }
        auto send_buffers = std::map<RankId, std::vector<T>>{};
        for (const auto &[destiny, num_values]: num_values_per_destiny) {
            send_buffers[destiny].reserve(num_values);
        }

        // One pass over the local values, in the order of the blocks to send: the blocks for other ranks are
        // appended to their buffers, and the blocks for this rank are copied straight to their new place. Both lists
        // of blocks for this rank hold the overlays of the blocks it has in the initial grid with those it has in
        // the final grid, in the same order: the i-th block to send to myself is the i-th block to receive from
        // myself, in the local coordinates of each grid
        const auto &blocks_to_receive_from_myself = blocks_from(inter_comm_rank);
        std::size_t num_blocks_copied_to_myself = 0;
        for (std::size_t i = 0; i < blocks_to_send.size(); ++i) {
            if (destinies[i] != rank_final_comm) {
                append_data(_local_values, blocks_to_send[i], send_buffers.at(destinies[i]));
                continue;
            }
            if (num_blocks_copied_to_myself == blocks_to_receive_from_myself.size()) {
                throw std::logic_error(
                        "The blocks to send to and to receive from the same rank do not match");
            }
            copy_block(_local_values, blocks_to_send[i], new_local_values_view,
                       blocks_to_receive_from_myself[num_blocks_copied_to_myself]);
            ++num_blocks_copied_to_myself;
        }
        if (num_blocks_copied_to_myself != blocks_to_receive_from_myself.size()) {
            throw std::logic_error(
                    "The blocks to send to and to receive from the same rank do not match");
        }

        auto pending_sends = async_send(send_buffers, inter_communicator);

        // Each source sends this rank one message, except this rank itself, whose blocks were copied above
        auto num_messages_to_receive = static_cast<int>(blocks_to_receive_per_source.size());
        if (not blocks_to_receive_from_myself.empty()) { num_messages_to_receive -= 1; }

        for (int i = 0; i < num_messages_to_receive; i++) {
            const auto [source, data] =
                    mpi::block_receive<T>(inter_communicator.get_inter_communicator());

            process_received_blocks(std::span{data}, new_local_values_view, blocks_from(source));
        }

        pending_sends.wait();

        return {std::move(new_local_values), dimensions};
    }
}// namespace reshuffle::internal

#endif//RESHUFFLE_GENERAL_DATA_EXCHANGER_HPP
