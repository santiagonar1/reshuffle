#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <reshuffle/mpi_handle.hpp>
#include <reshuffle/mpi_utils.hpp>

using namespace reshuffle::mpi;

using testing::Eq;

TEST(UniqueComm, OwnsACommunicatorCreatedByTheProgram) {
    MPI_Comm duplicate{};
    MPI_Comm_dup(MPI_COMM_WORLD, &duplicate);
    const auto comm = UniqueComm{duplicate};

    int comparison{};
    MPI_Comm_compare(comm.get(), MPI_COMM_WORLD, &comparison);
    // Same ranks in the same order, but a different communicator: messages on one never match messages on the other
    EXPECT_THAT(comparison, Eq(MPI_CONGRUENT));
    EXPECT_THAT(get_num_ranks(comm.get()), Eq(get_num_ranks(MPI_COMM_WORLD)));
}

TEST(UniqueGroup, OwnsAGroupCreatedByTheProgram) {
    MPI_Group world_group{};
    MPI_Comm_group(MPI_COMM_WORLD, &world_group);
    const auto group = UniqueGroup{world_group};

    int group_size{};
    MPI_Group_size(group.get(), &group_size);
    EXPECT_THAT(group_size, Eq(get_num_ranks(MPI_COMM_WORLD).value()));
}
