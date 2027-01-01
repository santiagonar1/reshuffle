#ifndef RESHUFFLE_MPI_UTILS_HPP
#define RESHUFFLE_MPI_UTILS_HPP

#include <algorithm>
#include <mpi.h>
#include <optional>
#include <vector>

#include "concepts.hpp"
#include "mpi_handle.hpp"
#include "rank_id.hpp"
#include "serialize.hpp"
#include "utils.hpp"

#include <expected>
#include <map>
#include <numeric>
#include <span>

namespace reshuffle::mpi {

    namespace internal {
        struct ReceivedMessageInformation {
            int source;
            int tag;
            int num_elements;
        };

        [[nodiscard]] auto get_num_elements(const MPI_Status &status, const MPI_Datatype &datatype)
                -> int;

        [[nodiscard]] auto block_until_message_is_received(const MPI_Datatype &datatype,
                                                           const MPI_Comm &comm)
                -> ReceivedMessageInformation;
    }// namespace internal

    enum class ToMPIDatatypeError { INVALID_DATATYPE };

    template<concepts::MPIType DATATYPE>
    [[nodiscard]] auto to_mpi_datatype() -> std::expected<MPI_Datatype, ToMPIDatatypeError> {
        if (std::is_same_v<DATATYPE, int>) { return MPI_INT; }
        if (std::is_same_v<DATATYPE, float>) { return MPI_FLOAT; }
        if (std::is_same_v<DATATYPE, double>) { return MPI_DOUBLE; }
        if (std::is_same_v<DATATYPE, std::byte>) { return MPI_BYTE; }
        if (std::is_same_v<DATATYPE, char>) { return MPI_CHAR; }
        if (std::is_same_v<DATATYPE, unsigned char>) { return MPI_UNSIGNED_CHAR; }
        if (std::is_same_v<DATATYPE, short>) { return MPI_SHORT; }
        if (std::is_same_v<DATATYPE, unsigned short>) { return MPI_UNSIGNED_SHORT; }
        if (std::is_same_v<DATATYPE, unsigned int>) { return MPI_UNSIGNED; }
        if (std::is_same_v<DATATYPE, long>) { return MPI_LONG; }
        if (std::is_same_v<DATATYPE, unsigned long>) { return MPI_UNSIGNED_LONG; }
        if (std::is_same_v<DATATYPE, long long>) { return MPI_LONG_LONG; }
        if (std::is_same_v<DATATYPE, unsigned long long>) { return MPI_UNSIGNED_LONG_LONG; }
        if (std::is_same_v<DATATYPE, bool>) { return MPI_C_BOOL; }
        if (std::is_same_v<DATATYPE, long double>) { return MPI_LONG_DOUBLE; }


        return std::unexpected(ToMPIDatatypeError::INVALID_DATATYPE);
    }

    enum class MPIError { COMM_IS_NULL, RANK_NOT_IN_COMM };

    [[nodiscard]] auto get_rank_id(const MPI_Comm &comm) -> std::expected<RankId, MPIError>;

    [[nodiscard]] auto is_root(const MPI_Comm &comm) -> bool;

    [[nodiscard]] auto get_num_ranks(const MPI_Comm &comm) -> std::expected<int, MPIError>;

    [[nodiscard]] auto is_comm_null(const MPI_Comm &comm) -> bool;

    [[nodiscard]] auto get_sub_comm(const MPI_Comm &base_comm, const std::vector<RankId> &ranks)
            -> std::expected<MPI_Comm, MPIError>;

    [[nodiscard]] auto get_group(const MPI_Comm &comm) -> std::expected<UniqueGroup, MPIError>;

    [[nodiscard]] auto belongs_to_comm(const MPI_Comm &comm) -> bool;

    [[nodiscard]] auto get_sub_group(const MPI_Group &group, const std::vector<RankId> &ranks)
            -> UniqueGroup;

    [[nodiscard]] auto is_sub_comm(const MPI_Comm &comm, const MPI_Comm &possible_sub_comm) -> bool;

    // A send that has been started with async_send. For values that are serialized, it owns the bytes that MPI reads
    // from until the send completes. The send is complete once wait() returns; if it has not been waited for, the
    // destructor waits for it, so that the bytes are never released while MPI may still read them. This means that
    // destroying a SendRequest blocks until its message is received (or buffered by MPI).
    //
    // It can be moved, but not copied: a copy would refer to the same MPI request
    class SendRequest {
    public:
        SendRequest() = default;
        explicit SendRequest(MPI_Request request, std::vector<std::byte> buffer = {});
        SendRequest(const SendRequest &) = delete;
        auto operator=(const SendRequest &) -> SendRequest & = delete;
        SendRequest(SendRequest &&other) noexcept;
        // Waits for the send this object held before taking over the other one
        auto operator=(SendRequest &&other) noexcept -> SendRequest &;
        ~SendRequest();

        // Blocks until the send completes. Does nothing if it has already completed
        auto wait() -> void;
        // Whether the send has completed, without blocking
        [[nodiscard]] auto is_complete() -> bool;

    private:
        // MPI reads from this buffer until the send completes. Moving a std::vector keeps its elements where they are,
        // so moving a SendRequest does not invalidate the pointer given to MPI
        std::vector<std::byte> _buffer;
        MPI_Request _request = MPI_REQUEST_NULL;
    };

    // As with MPI_Isend, the values must not be modified or destroyed until the send completes
    template<concepts::MPIType T>
    [[nodiscard]] auto async_send(std::span<T> values, const RankId destiny, const MPI_Comm &comm)
            -> SendRequest {
        auto request = MPI_Request{};
        MPI_Isend(values.data(), static_cast<int>(values.size()),
                  mpi::to_mpi_datatype<std::remove_cv_t<T>>().value(), destiny, 0, comm, &request);
        return SendRequest{request};
    }

    // The bytes of the values are sent as they are, from where they are: as for MPI types, the values must not be
    // modified or destroyed until the send completes
    template<concepts::BulkCopyable T>
    [[nodiscard]] auto async_send(std::span<T> values, const RankId destiny, const MPI_Comm &comm)
            -> SendRequest {
        auto request = MPI_Request{};
        MPI_Isend(values.data(), static_cast<int>(values.size_bytes()), MPI_BYTE, destiny, 0, comm,
                  &request);
        return SendRequest{request};
    }

    // The values are serialized into a buffer that the returned SendRequest owns: they can be modified or destroyed
    // as soon as this function returns
    template<concepts::NeedsSerialization T>
        requires concepts::Serializable<T>
    [[nodiscard]] auto async_send(std::span<T> values, const RankId destiny, const MPI_Comm &comm)
            -> SendRequest {
        auto serialized_values = reshuffle::internal::serialize(values);
        auto request = MPI_Request{};
        MPI_Isend(serialized_values.data(), static_cast<int>(serialized_values.size()), MPI_BYTE,
                  destiny, 0, comm, &request);
        return SendRequest{request, std::move(serialized_values)};
    }

    template<concepts::MPIType T>
    [[nodiscard]] auto block_receive(const MPI_Comm &comm) -> std::pair<RankId, std::vector<T>> {

        const auto [source, tag, count] = internal::block_until_message_is_received(
                mpi::to_mpi_datatype<std::remove_cv_t<T>>().value(), comm);

        auto values = std::vector<T>(count);
        MPI_Recv(values.data(), count, mpi::to_mpi_datatype<std::remove_cv_t<T>>().value(), source,
                 tag, comm, MPI_STATUS_IGNORE);

        return {source, std::move(values)};
    }

    // Receives the bytes straight into the values
    template<concepts::BulkCopyable T>
    [[nodiscard]] auto block_receive(const MPI_Comm &comm) -> std::pair<RankId, std::vector<T>> {
        const auto [source, tag, num_bytes] =
                internal::block_until_message_is_received(MPI_BYTE, comm);

        auto values = std::vector<T>(static_cast<std::size_t>(num_bytes) / sizeof(T));
        MPI_Recv(values.data(), num_bytes, MPI_BYTE, source, tag, comm, MPI_STATUS_IGNORE);

        return {source, std::move(values)};
    }

    template<concepts::NeedsSerialization T>
        requires concepts::Serializable<T>
    [[nodiscard]] auto block_receive(const MPI_Comm &comm) -> std::pair<RankId, std::vector<T>> {
        const auto [source, tag, count] = internal::block_until_message_is_received(MPI_BYTE, comm);

        auto buffer = std::vector<std::byte>(count);
        MPI_Recv(buffer.data(), count, MPI_BYTE, source, tag, comm, MPI_STATUS_IGNORE);

        auto values = reshuffle::internal::deserialize<T>(buffer);
        return {source, std::move(values)};
    }

    namespace internal {
        // Scatters the values, each of them sent as units_per_value elements of datatype
        template<typename T>
        [[nodiscard]] auto scatter_values_as(std::span<T> values,
                                             const std::map<RankId, int> &values_per_rank,
                                             const RankId root, const MPI_Comm &comm,
                                             MPI_Datatype datatype, const int units_per_value)
                -> std::vector<T> {
            const auto num_ranks = get_num_ranks(comm).value();

            auto num_units_per_rank = std::vector<int>(num_ranks);
            for (int i = 0; i < num_ranks; ++i) {
                num_units_per_rank[i] =
                        reshuffle::internal::find(values_per_rank, i).value_or(0) * units_per_value;
            }

            auto num_units_to_receive{0};
            MPI_Scatter(num_units_per_rank.data(), 1, MPI_INT, &num_units_to_receive, 1, MPI_INT,
                        root, comm);

            auto displacements = std::vector<int>(num_ranks + 1);
            std::partial_sum(num_units_per_rank.begin(), num_units_per_rank.end(),
                             displacements.begin() + 1);

            auto received_values = std::vector<T>(num_units_to_receive / units_per_value);
            MPI_Scatterv(values.data(), num_units_per_rank.data(), displacements.data(), datatype,
                         received_values.data(), num_units_to_receive, datatype, root, comm);

            return received_values;
        }
    }// namespace internal

    template<concepts::MPIType T>
    [[nodiscard]] auto block_scatter(std::span<T> values,
                                     const std::map<RankId, int> &values_per_rank,
                                     const RankId root, const MPI_Comm &comm) -> std::vector<T> {
        return internal::scatter_values_as(values, values_per_rank, root, comm,
                                           to_mpi_datatype<T>().value(), 1);
    }

    // The bytes of the values are scattered as they are, and received straight into the values
    template<concepts::BulkCopyable T>
    [[nodiscard]] auto block_scatter(std::span<T> values,
                                     const std::map<RankId, int> &values_per_rank,
                                     const RankId root, const MPI_Comm &comm) -> std::vector<T> {
        return internal::scatter_values_as(values, values_per_rank, root, comm, MPI_BYTE,
                                           static_cast<int>(sizeof(T)));
    }

    namespace internal {
        template<typename T>
        [[nodiscard]] auto get_send_buffer_and_mapping(std::span<T> values,
                                                       const std::map<RankId, int> &values_per_rank,
                                                       const int num_ranks, const RankId root)
                -> std::tuple<std::vector<T>, std::vector<std::byte>, std::map<RankId, int>> {
            auto bytes_per_rank = std::map<RankId, int>{};
            auto bytes_to_send = std::vector<std::byte>{};
            auto num_values_per_rank = std::vector<int>(num_ranks);

            for (int i = 0; i < num_ranks; ++i) {
                num_values_per_rank[i] = reshuffle::internal::find(values_per_rank, i).value_or(0);
            }

            // TODO: This can be simplified if we have a T with fixed size
            auto num_values_serialized{0};
            for (int i = 0; i < root; ++i) {
                const auto bytes = reshuffle::internal::serialize(
                        values.subspan(num_values_serialized, num_values_per_rank[i]));
                bytes_per_rank[i] = static_cast<int>(bytes.size());
                bytes_to_send.append_range(bytes);
                num_values_serialized += num_values_per_rank[i];
            }

            bytes_per_rank[root] = 0;
            const auto num_values_to_send_myself = num_values_per_rank[root];
            auto my_values = std::vector<T>{values.begin() + num_values_serialized,
                                            values.begin() + num_values_serialized +
                                                    num_values_to_send_myself};
            num_values_serialized += num_values_per_rank[root];

            for (RankId i = root + 1; i < num_ranks; ++i) {
                const auto bytes = reshuffle::internal::serialize(
                        values.subspan(num_values_serialized, num_values_per_rank[i]));
                bytes_per_rank[i] = static_cast<int>(bytes.size());
                bytes_to_send.append_range(bytes);
                num_values_serialized += num_values_per_rank[i];
            }

            return {std::move(my_values), std::move(bytes_to_send), std::move(bytes_per_rank)};
        }

        template<concepts::FixedSizeSerializable T>
        [[nodiscard]] auto get_num_bytes() -> int {
            return static_cast<int>(reshuffle::internal::get_serialized_size<T>());
        }

        template<concepts::FixedSizeSerializable T>
        [[nodiscard]] auto get_send_buffer_and_mapping(std::span<T> values,
                                                       const std::map<RankId, int> &values_per_rank,
                                                       const int num_ranks, const RankId root)
                -> std::tuple<std::vector<T>, std::vector<std::byte>, std::map<RankId, int>> {
            auto bytes_per_rank = std::map<RankId, int>{};
            const auto num_bytes_per_value = get_num_bytes<T>();
            auto num_values_per_rank = std::vector<int>(num_ranks);

            for (int i = 0; i < num_ranks; ++i) {
                num_values_per_rank[i] = reshuffle::internal::find(values_per_rank, i).value_or(0);
                bytes_per_rank[i] = num_values_per_rank[i] * num_bytes_per_value;
            }

            const auto num_bytes_to_send_to_myself = bytes_per_rank[root];
            const auto buffer_size =
                    values.size() * num_bytes_per_value - num_bytes_to_send_to_myself;
            auto bytes_to_send = std::vector<std::byte>{buffer_size};

            auto accumulated_values = std::vector<int>(num_ranks + 1);
            std::partial_sum(num_values_per_rank.begin(), num_values_per_rank.end(),
                             accumulated_values.begin() + 1);

            const auto range_values_in_root =
                    std::pair{accumulated_values[root], accumulated_values[root + 1]};
            const auto num_serialized_values_before_root =
                    range_values_in_root.first * num_bytes_per_value;

            reshuffle::internal::serialize(values.subspan(0, range_values_in_root.first),
                                           std::span{bytes_to_send});
            reshuffle::internal::serialize(
                    values.subspan(range_values_in_root.second),
                    std::span{bytes_to_send.begin() + num_serialized_values_before_root,
                              bytes_to_send.end()});

            bytes_per_rank[root] = 0;
            auto my_values = std::vector<T>{values.begin() + range_values_in_root.first,
                                            values.begin() + range_values_in_root.second};

            return {std::move(my_values), std::move(bytes_to_send), std::move(bytes_per_rank)};
        }
    }// namespace internal

    template<concepts::NeedsSerialization T>
        requires concepts::Serializable<T>
    [[nodiscard]] auto block_scatter(std::span<T> values,
                                     const std::map<RankId, int> &values_per_rank,
                                     const RankId root, const MPI_Comm &comm) -> std::vector<T> {
        const auto rank = get_rank_id(comm);


        if (rank == root) {
            const auto num_ranks = get_num_ranks(comm).value();
            auto [my_values, bytes_to_send, bytes_per_rank] =
                    internal::get_send_buffer_and_mapping(values, values_per_rank, num_ranks, root);

            const auto _ = block_scatter(std::span{bytes_to_send}, bytes_per_rank, root, comm);

            return std::move(my_values);
        }

        auto dummy_bytes = std::vector<std::byte>{};
        const auto dummy_values_per_rank = std::map<RankId, int>{};
        const auto received_bytes =
                block_scatter(std::span{dummy_bytes}, dummy_values_per_rank, root, comm);

        return reshuffle::internal::deserialize<T>(received_bytes);
    }

}// namespace reshuffle::mpi

#endif//RESHUFFLE_MPI_UTILS_HPP
