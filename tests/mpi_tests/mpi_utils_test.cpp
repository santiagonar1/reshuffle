#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <mpi.h>
#include <reshuffle/mpi_utils.hpp>

#include "aggregate_data.hpp"
#include "autopas_particle.hpp"
#include "context_creation.hpp"
#include "fixed_size_data.hpp"
#include "trivially_copyable_data.hpp"

using namespace reshuffle::internal;
using namespace reshuffle::mpi;
using namespace reshuffle::mpi::internal;

using testing::Eq;

TEST(ToMPIDatatype, ConvertsDatatypeToMPIDatatype) {
    EXPECT_THAT(to_mpi_datatype<int>(), Eq(MPI_INT));
    EXPECT_THAT(to_mpi_datatype<float>(), Eq(MPI_FLOAT));
    EXPECT_THAT(to_mpi_datatype<double>(), Eq(MPI_DOUBLE));
    EXPECT_THAT(to_mpi_datatype<std::byte>(), Eq(MPI_BYTE));
    EXPECT_THAT(to_mpi_datatype<char>(), Eq(MPI_CHAR));
    EXPECT_THAT(to_mpi_datatype<unsigned char>(), Eq(MPI_UNSIGNED_CHAR));
    EXPECT_THAT(to_mpi_datatype<short>(), Eq(MPI_SHORT));
    EXPECT_THAT(to_mpi_datatype<unsigned short>(), Eq(MPI_UNSIGNED_SHORT));
    EXPECT_THAT(to_mpi_datatype<unsigned int>(), Eq(MPI_UNSIGNED));
    EXPECT_THAT(to_mpi_datatype<long>(), Eq(MPI_LONG));
    EXPECT_THAT(to_mpi_datatype<unsigned long>(), Eq(MPI_UNSIGNED_LONG));
    EXPECT_THAT(to_mpi_datatype<long long>(), Eq(MPI_LONG_LONG));
    EXPECT_THAT(to_mpi_datatype<unsigned long long>(), Eq(MPI_UNSIGNED_LONG_LONG));
    EXPECT_THAT(to_mpi_datatype<bool>(), Eq(MPI_C_BOOL));
    EXPECT_THAT(to_mpi_datatype<long double>(), Eq(MPI_LONG_DOUBLE));
}


TEST(GetRankId, ReturnsRankId) {
    auto rank{MPI_ERR_RANK};
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    EXPECT_THAT(get_rank_id(MPI_COMM_WORLD).value(), Eq(rank));
}

TEST(GetRankId, ReturnErrorIfCommIsNull) {
    EXPECT_THAT(get_rank_id(MPI_COMM_NULL).error(), Eq(MPIError::COMM_IS_NULL));
}

TEST(GetRankId, ReturnsErrorIfRankNotInComm) {
    const auto comm_rank_0 = get_sub_comm(MPI_COMM_WORLD, std::vector{0}).value_or(MPI_COMM_NULL);

    if (is_root(MPI_COMM_WORLD)) {
        EXPECT_TRUE(get_rank_id(comm_rank_0).has_value());
    } else {
        // TODO: Find a way to actually check this, as comm_rank_0 is, for rank 1, MPI_COMM_NULL
        EXPECT_FALSE(get_rank_id(comm_rank_0).has_value());
    }
}

TEST(IsRoot, ReturnsTrueForRankZero) {
    auto rank{MPI_ERR_RANK};
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    if (rank == 0) { EXPECT_TRUE(is_root(MPI_COMM_WORLD)); }
}

TEST(IsRoot, ReturnsFalseIfRankNotZero) {
    auto rank{MPI_ERR_RANK};
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    if (rank != 0) { EXPECT_FALSE(is_root(MPI_COMM_WORLD)); }
}

TEST(IsRoot, ReturnsFalseIfRankNotInComm) { EXPECT_FALSE(is_root(MPI_COMM_NULL)); }

TEST(GetNumRanks, ReturnsTheNumberOfRanks) {
    auto num_ranks{0};
    MPI_Comm_size(MPI_COMM_WORLD, &num_ranks);

    EXPECT_THAT(get_num_ranks(MPI_COMM_WORLD), Eq(num_ranks));
}

TEST(GetNumRanks, ReturnsErrorIfCommIsNull) {
    EXPECT_THAT(get_num_ranks(MPI_COMM_NULL).error(), Eq(MPIError::COMM_IS_NULL));
}

TEST(IsCommNull, ReturnsTrueIfCommIsNull) { EXPECT_TRUE(is_comm_null(MPI_COMM_NULL)); }

TEST(IsCommNull, ReturnsFalseIfCommNotNull) { EXPECT_FALSE(is_comm_null(MPI_COMM_WORLD)); }

TEST(GetSubComm, CreatesAnMPISubcommunicator) {
    auto comm_rank_0 = get_sub_comm(MPI_COMM_WORLD, std::vector(1, 0)).value_or(MPI_COMM_NULL);

    if (is_root(MPI_COMM_WORLD)) {
        EXPECT_THAT(get_num_ranks(comm_rank_0), Eq(1));
        MPI_Comm_free(&comm_rank_0);
    }
}

TEST(GetSubComm, ReturnsErrorIfBaseCommIsNull) {
    EXPECT_THAT(get_sub_comm(MPI_COMM_NULL, std::vector(1, 0)).error(), Eq(MPIError::COMM_IS_NULL));
}

TEST(GetSubComm, ReturnsErrorIfRequestedRankNotInComm) {
    const auto available_ranks = get_num_ranks(MPI_COMM_WORLD).value();
    const auto rank_not_in_comm = available_ranks;
    EXPECT_THAT(get_sub_comm(MPI_COMM_WORLD, std::vector{rank_not_in_comm}).error(),
                Eq(MPIError::RANK_NOT_IN_COMM));
}

TEST(GetGroup, ReturnsTheGroupOfTheCommunicator) {
    const auto group = get_group(MPI_COMM_WORLD);
    ASSERT_TRUE(group.has_value());

    int group_size{};
    MPI_Group_size(group->get(), &group_size);
    EXPECT_THAT(group_size, Eq(get_num_ranks(MPI_COMM_WORLD).value()));
}

TEST(GetGroup, ReturnsErrorIfCommIsNull) {
    EXPECT_THAT(get_group(MPI_COMM_NULL).error(), Eq(MPIError::COMM_IS_NULL));
}

TEST(GetSubGroup, ContainsOnlyTheRequestedRanks) {
    const auto group = get_group(MPI_COMM_WORLD).value();
    const auto sub_group = get_sub_group(group.get(), std::vector{0});

    int sub_group_size{};
    MPI_Group_size(sub_group.get(), &sub_group_size);
    EXPECT_THAT(sub_group_size, Eq(1));
}

TEST(BelongsToComm, ReturnsTrueIfRankInCommunicator) {
    const auto comm_rank_0 =
            get_sub_comm(MPI_COMM_WORLD, std::vector(1, 0)).value_or(MPI_COMM_NULL);

    if (is_root(MPI_COMM_WORLD)) { EXPECT_TRUE(reshuffle::mpi::belongs_to_comm(comm_rank_0)); }
}

TEST(BelongsToComm, ReturnsFalseIfRankNotInCommunicator) {
    const auto comm_rank_1 =
            get_sub_comm(MPI_COMM_WORLD, std::vector(1, 1)).value_or(MPI_COMM_NULL);

    if (is_root(MPI_COMM_WORLD)) { EXPECT_FALSE(reshuffle::mpi::belongs_to_comm(comm_rank_1)); }
}

TEST(BelongsToComm, ReturnsFalseIfMPICommNullPassed) {
    EXPECT_FALSE(reshuffle::mpi::belongs_to_comm(MPI_COMM_NULL));
}

TEST(IsSubComm, ReturnsTrueIfSubComm) {
    const auto comm_rank_0 =
            get_sub_comm(MPI_COMM_WORLD, std::vector(1, 0)).value_or(MPI_COMM_NULL);
    EXPECT_TRUE(reshuffle::mpi::is_sub_comm(MPI_COMM_WORLD, comm_rank_0));
}

TEST(IsSubComm, ReturnsFalseIfNotSubComm) {
    const auto comm_rank_0 =
            get_sub_comm(MPI_COMM_WORLD, std::vector(1, 0)).value_or(MPI_COMM_NULL);
    const auto comm_rank_1 =
            get_sub_comm(MPI_COMM_WORLD, std::vector(1, 1)).value_or(MPI_COMM_NULL);
    EXPECT_FALSE(reshuffle::mpi::is_sub_comm(comm_rank_0, comm_rank_1));
}

TEST(IsSubComm, OnlyNeedsToBeCalledByRanksInComm) {
    const auto comm_rank_0 = get_sub_comm(MPI_COMM_WORLD, std::vector{0}).value_or(MPI_COMM_NULL);

    if (is_root(MPI_COMM_WORLD)) { EXPECT_TRUE(is_sub_comm(comm_rank_0, comm_rank_0)); }
}

TEST(IsSubComm, CommunicatorIsSubCommOfItself) {
    EXPECT_TRUE(reshuffle::mpi::is_sub_comm(MPI_COMM_WORLD, MPI_COMM_WORLD));
}


TEST(AsyncSend, CanBeUsedToSendValuesFromOneRankToAnother) {
    auto values = is_root(MPI_COMM_WORLD) ? std::vector{1, 2, 3} : std::vector<int>(3);

    if (is_root(MPI_COMM_WORLD)) {
        auto request = async_send(std::span{values}, 1, MPI_COMM_WORLD);
        request.wait();
    } else {
        MPI_Recv(values.data(), static_cast<int>(values.size()), MPI_INT, 0, 0, MPI_COMM_WORLD,
                 MPI_STATUS_IGNORE);
    }

    EXPECT_THAT(values, Eq(std::vector{1, 2, 3}));
}

TEST(AsyncSend, CanBeUsedWithNonFundamentalDatatypes) {
    auto values = std::vector<AggregateData>{};
    if (is_root(MPI_COMM_WORLD)) {
        values = {AggregateData{"one", 1}, AggregateData{"two", 2}, AggregateData{"three", 3}};
    }

    if (is_root(MPI_COMM_WORLD)) {
        auto request = async_send(std::span{values}, 1, MPI_COMM_WORLD);
        request.wait();
    } else {
        MPI_Status status;

        MPI_Probe(MPI_ANY_SOURCE, MPI_ANY_TAG, MPI_COMM_WORLD, &status);

        int count;
        MPI_Get_count(&status, MPI_BYTE, &count);

        auto buffer = std::vector<std::byte>(count);

        MPI_Recv(buffer.data(), static_cast<int>(buffer.size()), MPI_BYTE, 0, 0, MPI_COMM_WORLD,
                 MPI_STATUS_IGNORE);

        values = reshuffle::internal::deserialize<AggregateData>(buffer);
    }

    EXPECT_THAT(values, Eq(std::vector{AggregateData{"one", 1}, AggregateData{"two", 2},
                                       AggregateData{"three", 3}}));
}

// PaddedData takes 16 bytes, but only 9 once serialized: receiving exactly its bytes shows they were not serialized
TEST(AsyncSend, SendsTheBytesOfBulkCopyableDataAsTheyAre) {
    const auto expected = std::vector{PaddedData{'a', 1.5}, PaddedData{'b', 2.5}};

    if (is_root(MPI_COMM_WORLD)) {
        auto values = expected;
        auto request = async_send(std::span{values}, 1, MPI_COMM_WORLD);
        request.wait();
    } else {
        MPI_Status status{};
        MPI_Probe(0, MPI_ANY_TAG, MPI_COMM_WORLD, &status);
        EXPECT_THAT(get_num_elements(status, MPI_BYTE),
                    Eq(static_cast<int>(expected.size() * sizeof(PaddedData))));

        auto values = std::vector<PaddedData>(expected.size());
        MPI_Recv(values.data(), static_cast<int>(values.size() * sizeof(PaddedData)), MPI_BYTE, 0,
                 status.MPI_TAG, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        EXPECT_THAT(values, Eq(expected));
    }
}

// Both ranks send each other a message before receiving. A message this large is not buffered by MPI (rendezvous
// protocol), so if async_send waited for its send to complete, both ranks would wait forever
TEST(AsyncSend, DoesNotWaitForTheSendOfSerializedValuesToComplete) {
    constexpr auto num_values = 100'000;
    const auto rank = get_rank_id(MPI_COMM_WORLD).value();
    const auto other_rank = 1 - rank;

    auto values = std::vector<AggregateData>{};
    values.reserve(num_values);
    for (int i = 0; i < num_values; ++i) {
        values.push_back(AggregateData{"value", (rank * num_values) + i});
    }

    auto request = async_send(std::span{values}, other_rank, MPI_COMM_WORLD);
    const auto [source, received_values] = block_receive<AggregateData>(MPI_COMM_WORLD);
    request.wait();

    EXPECT_THAT(source, Eq(other_rank));
    ASSERT_THAT(received_values.size(), Eq(num_values));
    EXPECT_THAT(received_values.front(), Eq(AggregateData{"value", other_rank * num_values}));
    EXPECT_THAT(received_values.back(),
                Eq(AggregateData{"value", (other_rank * num_values) + num_values - 1}));
}

// The serialized values belong to the request, so the values can be destroyed right after the call
TEST(AsyncSend, LetsTheSerializedValuesBeDestroyedBeforeTheSendCompletes) {
    const auto expected = std::vector{AggregateData{"one", 1}, AggregateData{"two", 2}};

    if (is_root(MPI_COMM_WORLD)) {
        auto request = [&expected] {
            auto values = expected;
            return async_send(std::span{values}, 1, MPI_COMM_WORLD);
        }();
        request.wait();
    } else {
        const auto [source, values] = block_receive<AggregateData>(MPI_COMM_WORLD);
        EXPECT_THAT(values, Eq(expected));
    }
}

TEST(SendRequest, IsCompleteAfterWaiting) {
    auto values = std::vector{AggregateData{"one", 1}};

    if (is_root(MPI_COMM_WORLD)) {
        auto request = async_send(std::span{values}, 1, MPI_COMM_WORLD);
        request.wait();
        EXPECT_TRUE(request.is_complete());
    } else {
        const auto _ = block_receive<AggregateData>(MPI_COMM_WORLD);
    }
}

TEST(SendRequest, IsCompleteIfItHoldsNoSend) {
    auto request = SendRequest{};
    EXPECT_TRUE(request.is_complete());
    request.wait();
}

TEST(SendRequest, WaitsForTheSendWhenDestroyed) {
    const auto expected = std::vector{AggregateData{"one", 1}};

    if (is_root(MPI_COMM_WORLD)) {
        {
            auto values = expected;
            const auto request = async_send(std::span{values}, 1, MPI_COMM_WORLD);
        }
    } else {
        const auto [source, values] = block_receive<AggregateData>(MPI_COMM_WORLD);
        EXPECT_THAT(values, Eq(expected));
    }
}

TEST(SendRequest, KeepsTheSendWhenMoved) {
    const auto expected = std::vector{AggregateData{"one", 1}, AggregateData{"two", 2}};

    if (is_root(MPI_COMM_WORLD)) {
        auto values = expected;
        auto request = async_send(std::span{values}, 1, MPI_COMM_WORLD);
        auto moved_request = std::move(request);
        // The moved-from state is what this checks: it holds no send anymore
        // cppcheck-suppress accessMoved
        EXPECT_TRUE(request.is_complete());// NOLINT(bugprone-use-after-move)
        moved_request.wait();
        EXPECT_TRUE(moved_request.is_complete());
    } else {
        const auto [source, values] = block_receive<AggregateData>(MPI_COMM_WORLD);
        EXPECT_THAT(values, Eq(expected));
    }
}

TEST(BlockReceive, CanBeUsedToReceiveValuesFromOtherRank) {
    if (is_root(MPI_COMM_WORLD)) {
        const auto [source, values] = block_receive<int>(MPI_COMM_WORLD);

        EXPECT_THAT(source, Eq(1));
        EXPECT_THAT(values, Eq(std::vector{1, 2, 3}));
    } else {
        auto values = std::vector{1, 2, 3};
        MPI_Send(values.data(), static_cast<int>(values.size()), MPI_INT, 0, 0, MPI_COMM_WORLD);
    }
}

TEST(BlockReceive, CanBeUsedWithNonFundamentalDatatypes) {
    if (is_root(MPI_COMM_WORLD)) {
        const auto [source, values] = block_receive<AggregateData>(MPI_COMM_WORLD);

        EXPECT_THAT(source, Eq(1));
        EXPECT_THAT(values, Eq(std::vector{AggregateData{"one", 1}, AggregateData{"two", 2},
                                           AggregateData{"three", 3}}));
    } else {
        const auto values = std::vector{AggregateData{"one", 1}, AggregateData{"two", 2},
                                        AggregateData{"three", 3}};
        const auto bytes = reshuffle::internal::serialize(values);
        MPI_Send(bytes.data(), static_cast<int>(bytes.size()), MPI_BYTE, 0, 0, MPI_COMM_WORLD);
    }
}

TEST(BlockReceive, ReceivesTheBytesOfBulkCopyableDataAsTheyAre) {
    const auto expected = std::vector{PaddedData{'a', 1.5}, PaddedData{'b', 2.5}};

    if (is_root(MPI_COMM_WORLD)) {
        const auto [source, values] = block_receive<PaddedData>(MPI_COMM_WORLD);

        EXPECT_THAT(source, Eq(1));
        EXPECT_THAT(values, Eq(expected));
    } else {
        MPI_Send(expected.data(), static_cast<int>(expected.size() * sizeof(PaddedData)), MPI_BYTE,
                 0, 0, MPI_COMM_WORLD);
    }
}

TEST(BlockReceive, CanReceiveNoBulkCopyableData) {
    if (is_root(MPI_COMM_WORLD)) {
        const auto [source, values] = block_receive<PaddedData>(MPI_COMM_WORLD);

        EXPECT_THAT(source, Eq(1));
        EXPECT_TRUE(values.empty());
    } else {
        MPI_Send(nullptr, 0, MPI_BYTE, 0, 0, MPI_COMM_WORLD);
    }
}

TEST(GetNumElements, ReturnsNumberOfElementsInAReceivedMessage) {
    auto values = is_root(MPI_COMM_WORLD) ? std::vector{1, 2, 3} : std::vector<int>(3);
    if (is_root(MPI_COMM_WORLD)) {
        MPI_Send(values.data(), static_cast<int>(values.size()), MPI_INT, 1, 0, MPI_COMM_WORLD);
    } else {
        MPI_Status status{};
        MPI_Probe(MPI_ANY_SOURCE, MPI_ANY_TAG, MPI_COMM_WORLD, &status);
        const auto count = get_num_elements(status, MPI_INT);
        MPI_Recv(values.data(), static_cast<int>(values.size()), MPI_INT, 0, 0, MPI_COMM_WORLD,
                 MPI_STATUS_IGNORE);

        EXPECT_THAT(count, Eq(3));
    }
}

TEST(BlockScatter, CanScatterFundamentalDatatypes) {
    if (is_root(MPI_COMM_WORLD)) {
        auto values_to_scatter = std::vector{1, 2, 3};
        const auto values_per_rank = std::map<reshuffle::RankId, int>{{0, 1}, {1, 2}};
        const auto values =
                block_scatter(std::span{values_to_scatter}, values_per_rank, 0, MPI_COMM_WORLD);

        EXPECT_THAT(values, Eq(std::vector{1}));
    } else {
        auto dummy = std::vector<int>{};
        const auto values = block_scatter(std::span{dummy}, std::map<reshuffle::RankId, int>{}, 0,
                                          MPI_COMM_WORLD);
        EXPECT_THAT(values, Eq(std::vector{2, 3}));
    }
}

TEST(BlockScatter, CanBeUsedWithNonFundamentalDatatypes) {
    if (is_root(MPI_COMM_WORLD)) {
        auto values_to_scatter = std::vector{AggregateData{"one", 1}, AggregateData{"two", 2},
                                             AggregateData{"three", 3}};
        const auto values_per_rank = std::map<reshuffle::RankId, int>{{0, 1}, {1, 2}};
        const auto values =
                block_scatter(std::span{values_to_scatter}, values_per_rank, 0, MPI_COMM_WORLD);
        EXPECT_THAT(values, Eq(std::vector{AggregateData{"one", 1}}));
    } else {
        auto dummy = std::vector<AggregateData>{};
        const auto values = block_scatter(std::span{dummy}, std::map<reshuffle::RankId, int>{}, 0,
                                          MPI_COMM_WORLD);
        EXPECT_THAT(values, Eq(std::vector{AggregateData{"two", 2}, AggregateData{"three", 3}}));
    }
}

TEST(BlockScatter, WorksWithFixedSizedDatatypes) {
    if (is_root(MPI_COMM_WORLD)) {
        auto values_to_scatter = std::vector{FixedSizeData{1}, FixedSizeData{2}, FixedSizeData{3}};
        const auto values_per_rank = std::map<reshuffle::RankId, int>{{0, 1}, {1, 2}};
        const auto values =
                block_scatter(std::span{values_to_scatter}, values_per_rank, 0, MPI_COMM_WORLD);
        EXPECT_THAT(values, Eq(std::vector{FixedSizeData{1}}));
    } else {
        auto dummy = std::vector<FixedSizeData>{};
        const auto values = block_scatter(std::span{dummy}, std::map<reshuffle::RankId, int>{}, 0,
                                          MPI_COMM_WORLD);
        EXPECT_THAT(values, Eq(std::vector{FixedSizeData{2}, FixedSizeData{3}}));
    }
}

TEST(BlockScatter, WorksWithAutopasParticles) {
    const auto particles = std::vector{MoleculeLJ{{0, 1, 2}, {3, 4, 5}, 6, 7},
                                       MoleculeLJ{{8, 9, 10}, {11, 12, 13}, 14, 15},
                                       MoleculeLJ{{16, 17, 18}, {19, 20, 21}, 22, 23}};

    if (is_root(MPI_COMM_WORLD)) {
        auto values_to_scatter = particles;
        const auto values_per_rank = std::map<reshuffle::RankId, int>{{0, 1}, {1, 2}};
        const auto values =
                block_scatter(std::span{values_to_scatter}, values_per_rank, 0, MPI_COMM_WORLD);
        EXPECT_THAT(values, Eq(std::vector{particles[0]}));
    } else {
        auto dummy = std::vector<MoleculeLJ>{};
        const auto values = block_scatter(std::span{dummy}, std::map<reshuffle::RankId, int>{}, 0,
                                          MPI_COMM_WORLD);
        EXPECT_THAT(values, Eq(std::vector{particles[1], particles[2]}));
    }
}

TEST(BlockScatter, WorksWithBulkCopyableData) {
    const auto all_values =
            std::vector{PaddedData{'a', 1.5}, PaddedData{'b', 2.5}, PaddedData{'c', 3.5}};

    if (is_root(MPI_COMM_WORLD)) {
        auto values_to_scatter = all_values;
        const auto values_per_rank = std::map<reshuffle::RankId, int>{{0, 1}, {1, 2}};
        const auto values =
                block_scatter(std::span{values_to_scatter}, values_per_rank, 0, MPI_COMM_WORLD);
        EXPECT_THAT(values, Eq(std::vector{all_values[0]}));
    } else {
        auto dummy = std::vector<PaddedData>{};
        const auto values = block_scatter(std::span{dummy}, std::map<reshuffle::RankId, int>{}, 0,
                                          MPI_COMM_WORLD);
        EXPECT_THAT(values, Eq(std::vector{all_values[1], all_values[2]}));
    }
}

TEST(BlockScatter, ValuesPerRankIsOnlyRelevantForRootRank) {
    if (is_root(MPI_COMM_WORLD)) {
        auto values_to_scatter = std::vector{AggregateData{"one", 1}, AggregateData{"two", 2},
                                             AggregateData{"three", 3}};
        const auto values_per_rank = std::map<reshuffle::RankId, int>{{0, 1}, {1, 2}};
        const auto values =
                block_scatter(std::span{values_to_scatter}, values_per_rank, 0, MPI_COMM_WORLD);
        EXPECT_THAT(values, Eq(std::vector{AggregateData{"one", 1}}));
    } else {
        auto dummy = std::vector<AggregateData>{};
        const auto dummy_values_per_rank =
                std::map<reshuffle::RankId, int>{{0, 100'000}, {1, 100'000}};
        const auto values =
                block_scatter(std::span{dummy}, dummy_values_per_rank, 0, MPI_COMM_WORLD);
        EXPECT_THAT(values, Eq(std::vector{AggregateData{"two", 2}, AggregateData{"three", 3}}));
    }
}