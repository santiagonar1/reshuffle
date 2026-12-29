#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <reshuffle/mpi_handle.hpp>

#include <type_traits>
#include <utility>
#include <vector>

using namespace reshuffle::mpi;
using reshuffle::concepts::MPIHandleTraits;

using testing::ElementsAre;
using testing::Eq;
using testing::IsEmpty;

namespace {
    // Stands in for an MPI handle type: records every handle it frees, so that the tests can check that each one is
    // freed exactly once. Like MPI_Group_free and MPI_Comm_free, free() sets the handle to the null value
    struct RecordingTraits {
        using handle_type = int;
        static auto null() -> int { return -1; }
        static auto free(int &handle) -> void {
            freed.push_back(handle);
            handle = null();
        }

        static inline std::vector<int> freed{};
    };

    using RecordingHandle = UniqueHandle<RecordingTraits>;

    class UniqueHandleTest : public testing::Test {
    protected:
        void SetUp() override { RecordingTraits::freed.clear(); }
    };

    struct TraitsWithoutFree {
        using handle_type = int;
        static auto null() -> int { return -1; }
    };

    struct TraitsWithWrongNullType {
        using handle_type = int;
        static auto null() -> long { return -1; }
        static auto free(int &) -> void {}
    };

    struct TraitsWithoutHandleType {
        static auto null() -> int { return -1; }
        static auto free(int &) -> void {}
    };
}// namespace

static_assert(MPIHandleTraits<GroupTraits>);
static_assert(MPIHandleTraits<CommTraits>);
static_assert(MPIHandleTraits<RecordingTraits>);
static_assert(not MPIHandleTraits<TraitsWithoutFree>);
static_assert(not MPIHandleTraits<TraitsWithWrongNullType>);
static_assert(not MPIHandleTraits<TraitsWithoutHandleType>);

// A copy would free the same handle twice
static_assert(not std::is_copy_constructible_v<UniqueGroup>);
static_assert(not std::is_copy_assignable_v<UniqueGroup>);
static_assert(std::is_nothrow_move_constructible_v<UniqueGroup>);
static_assert(std::is_nothrow_move_assignable_v<UniqueGroup>);

TEST_F(UniqueHandleTest, HoldsNullByDefault) {
    {
        const auto handle = RecordingHandle{};
        EXPECT_THAT(handle.get(), Eq(RecordingTraits::null()));
    }
    EXPECT_THAT(RecordingTraits::freed, IsEmpty());
}

TEST_F(UniqueHandleTest, FreesHandleWhenDestroyed) {
    {
        const auto handle = RecordingHandle{3};
        EXPECT_THAT(handle.get(), Eq(3));
        EXPECT_THAT(RecordingTraits::freed, IsEmpty());
    }
    EXPECT_THAT(RecordingTraits::freed, ElementsAre(3));
}

TEST_F(UniqueHandleTest, MoveConstructionTransfersOwnership) {
    {
        auto original = RecordingHandle{3};
        const auto moved = RecordingHandle{std::move(original)};

        EXPECT_THAT(moved.get(), Eq(3));
        // The moved-from state is what this test checks
        // cppcheck-suppress accessMoved
        EXPECT_THAT(original.get(), Eq(RecordingTraits::null()));// NOLINT(bugprone-use-after-move)
        EXPECT_THAT(RecordingTraits::freed, IsEmpty());
    }
    EXPECT_THAT(RecordingTraits::freed, ElementsAre(3));
}

TEST_F(UniqueHandleTest, MoveAssignmentFreesCurrentHandleAndTakesTheOther) {
    {
        auto target = RecordingHandle{3};
        auto source = RecordingHandle{4};
        EXPECT_THAT(target.get(), Eq(3));

        target = std::move(source);

        EXPECT_THAT(RecordingTraits::freed, ElementsAre(3));
        EXPECT_THAT(target.get(), Eq(4));
        // The moved-from state is what this test checks
        // cppcheck-suppress accessMoved
        EXPECT_THAT(source.get(), Eq(RecordingTraits::null()));// NOLINT(bugprone-use-after-move)
    }
    EXPECT_THAT(RecordingTraits::freed, ElementsAre(3, 4));
}
