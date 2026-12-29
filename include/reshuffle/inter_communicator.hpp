#ifndef INTER_COMMUNICATOR_HPP
#define INTER_COMMUNICATOR_HPP

#include "rank_id.hpp"

#include <map>
#include <memory>
#include <mpi.h>
#include <optional>

namespace reshuffle::internal {

    struct MPICommDeleter {
        auto operator()(const MPI_Comm *comm) const -> void;
    };

    class InterCommunicator {
    public:
        enum class SelectCommunicator {
            INITIAL_COMM,
            FINAL_COMM,
        };

        InterCommunicator(MPI_Comm initial_comm, MPI_Comm final_comm);

        [[nodiscard]] auto get_inter_communicator() const -> MPI_Comm;
        [[nodiscard]] auto get_inter_comm_rank(RankId original_rank,
                                               SelectCommunicator original_comm) const -> RankId;
        [[nodiscard]] auto get_initial_comm_rank(RankId inter_comm_rank) const
                -> std::optional<RankId>;
        [[nodiscard]] auto get_initial_comm_rank() const -> std::optional<RankId>;
        [[nodiscard]] auto get_final_comm_rank(RankId inter_comm_rank) const
                -> std::optional<RankId>;
        [[nodiscard]] auto get_final_comm_rank() const -> std::optional<RankId>;

    private:
        // A duplicate (MPI_Comm_dup) of the larger of the two communicators, owned by this object and freed with it.
        // The exchange sends and receives on it with MPI_ANY_SOURCE and MPI_ANY_TAG, so on the
        // user's communicator it could take messages that are not its own: the user's (e.g. a halo exchange started by
        // a rank that already finished the exchange), or those of the next exchange. Messages on a duplicate can only
        // match messages on that same duplicate, and every InterCommunicator has its own. MPI_COMM_NULL on ranks in
        // neither communicator
        std::unique_ptr<const MPI_Comm, MPICommDeleter> _inter_communicator;
        std::map<RankId, RankId> _inter_comm_to_initial_comm;
        std::map<RankId, RankId> _inter_comm_to_final_comm;
        std::map<RankId, RankId> _initial_comm_to_inter_comm;
        std::map<RankId, RankId> _final_comm_to_inter_comm;
    };
}// namespace reshuffle::internal

#endif//INTER_COMMUNICATOR_HPP
