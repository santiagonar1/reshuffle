#include "reshuffle/mpi_utils.hpp"

#include <utility>

namespace reshuffle::mpi {
    namespace internal {
        auto get_num_elements(const MPI_Status &status, const MPI_Datatype &datatype) -> int {
            int count{};
            MPI_Get_count(&status, datatype, &count);
            return count;
        }

        auto block_until_message_is_received(const MPI_Datatype &datatype, const MPI_Comm &comm)
                -> ReceivedMessageInformation {
            MPI_Status status{};
            MPI_Probe(MPI_ANY_SOURCE, MPI_ANY_TAG, comm, &status);
            return {status.MPI_SOURCE, status.MPI_TAG, get_num_elements(status, datatype)};
        }
    }// namespace internal

    SendRequest::SendRequest(MPI_Request request, std::vector<std::byte> buffer)
        : _buffer(std::move(buffer)), _request(request) {}

    SendRequest::SendRequest(SendRequest &&other) noexcept
        : _buffer(std::move(other._buffer)),
          _request(std::exchange(other._request, MPI_REQUEST_NULL)) {}

    auto SendRequest::operator=(SendRequest &&other) noexcept -> SendRequest & {
        if (this != &other) {
            wait();
            _buffer = std::move(other._buffer);
            _request = std::exchange(other._request, MPI_REQUEST_NULL);
        }
        return *this;
    }

    SendRequest::~SendRequest() { wait(); }

    // MPI_Wait and MPI_Test return at once for MPI_REQUEST_NULL, and set the request to MPI_REQUEST_NULL once it
    // completes
    auto SendRequest::wait() -> void { MPI_Wait(&_request, MPI_STATUS_IGNORE); }

    auto SendRequest::is_complete() -> bool {
        auto flag = 0;
        MPI_Test(&_request, &flag, MPI_STATUS_IGNORE);
        return flag != 0;
    }

    auto get_rank_id(const MPI_Comm &comm) -> std::expected<RankId, MPIError> {
        if (is_comm_null(comm)) { return std::unexpected(MPIError::COMM_IS_NULL); }
        if (not belongs_to_comm(comm)) { return std::unexpected(MPIError::RANK_NOT_IN_COMM); }

        int rank{MPI_ERR_RANK};
        MPI_Comm_rank(comm, &rank);

        return rank;
    }

    auto is_root(const MPI_Comm &comm) -> bool {
        return belongs_to_comm(comm) and get_rank_id(comm) == 0;
    }

    auto get_num_ranks(const MPI_Comm &comm) -> std::expected<int, MPIError> {
        if (is_comm_null(comm)) { return std::unexpected(MPIError::COMM_IS_NULL); }
        if (not belongs_to_comm(comm)) { return std::unexpected(MPIError::RANK_NOT_IN_COMM); }

        int num_ranks{};
        MPI_Comm_size(comm, &num_ranks);

        return num_ranks;
    }

    auto is_comm_null(const MPI_Comm &comm) -> bool { return comm == MPI_COMM_NULL; }


    auto get_sub_comm(const MPI_Comm &base_comm, const std::vector<RankId> &ranks)
            -> std::expected<MPI_Comm, MPIError> {
        if (is_comm_null(base_comm)) { return std::unexpected(MPIError::COMM_IS_NULL); }
        if (not belongs_to_comm(base_comm)) { return std::unexpected(MPIError::RANK_NOT_IN_COMM); }

        const auto num_available_ranks = get_num_ranks(base_comm).value();

        if (const auto max_rank_id = *std::ranges::max_element(ranks);
            max_rank_id >= num_available_ranks) {
            return std::unexpected(MPIError::RANK_NOT_IN_COMM);
        }

        const auto base_group = get_group(base_comm).value();
        const auto sub_group = get_sub_group(base_group.get(), ranks);
        auto sub_comm{MPI_COMM_NULL};

        MPI_Comm_create_group(base_comm, sub_group.get(), 1, &sub_comm);
        return sub_comm;
    }

    auto get_group(const MPI_Comm &comm) -> std::expected<UniqueGroup, MPIError> {
        if (is_comm_null(comm)) { return std::unexpected(MPIError::COMM_IS_NULL); }
        if (not belongs_to_comm(comm)) { return std::unexpected(MPIError::RANK_NOT_IN_COMM); }

        MPI_Group group{};
        MPI_Comm_group(comm, &group);

        return UniqueGroup{group};
    }

    // Whether the calling process is part of comm. MPI only gives a process a handle to a communicator it is part of:
    // the others get MPI_COMM_NULL (e.g. from MPI_Comm_create_group or MPI_Comm_split). So this only checks that comm
    // is not MPI_COMM_NULL. An invalid handle (e.g. a copy of a freed communicator) cannot be detected portably: using
    // one is an error in the program
    auto belongs_to_comm(const MPI_Comm &comm) -> bool { return not is_comm_null(comm); }

    auto get_sub_group(const MPI_Group &group, const std::vector<RankId> &ranks) -> UniqueGroup {
        MPI_Group sub_group;
        MPI_Group_incl(group, static_cast<int>(ranks.size()), ranks.data(), &sub_group);
        return UniqueGroup{sub_group};
    }

    auto is_sub_comm(const MPI_Comm &comm, const MPI_Comm &possible_sub_comm) -> bool {
        if (not belongs_to_comm(comm)) { return false; }

        const auto group = get_group(comm);
        const auto subgroup = get_group(possible_sub_comm);

        auto local_result{false};
        if (group.has_value() and subgroup.has_value()) {
            MPI_Group raw_intersection;
            MPI_Group_intersection(group->get(), subgroup->get(), &raw_intersection);
            const auto intersection = UniqueGroup{raw_intersection};
            int comp;
            MPI_Group_compare(intersection.get(), subgroup->get(), &comp);

            // check if intersection == sub_comm (meaning that sub_comm is a subset of comm)
            local_result = comp != MPI_UNEQUAL;
        }

        auto is_sub_comm{false};

        MPI_Allreduce(&local_result, &is_sub_comm, 1, MPI_CXX_BOOL, MPI_LOR, comm);

        return is_sub_comm;
    }

}// namespace reshuffle::mpi
