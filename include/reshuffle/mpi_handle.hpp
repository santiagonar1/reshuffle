#ifndef RESHUFFLE_MPI_HANDLE_HPP
#define RESHUFFLE_MPI_HANDLE_HPP

#include "concepts.hpp"

#include <mpi.h>
#include <utility>

namespace reshuffle::mpi {
    // Owns an MPI handle (e.g. an MPI_Group) and frees it when destroyed, as given by Traits. Move-only: a copy would
    // free the same handle twice. After a move, the moved-from object holds the null handle.
    // Only for handles created by the program (with MPI_Comm_group, MPI_Comm_dup, ...), never for predefined ones such
    // as MPI_COMM_WORLD, which must not be freed
    template<concepts::MPIHandleTraits Traits>
    class UniqueHandle {
    public:
        using handle_type = typename Traits::handle_type;

        // Holds the null handle
        UniqueHandle() = default;

        // Takes ownership of handle
        explicit UniqueHandle(handle_type handle) : _handle{handle} {}

        UniqueHandle(UniqueHandle &&other) noexcept
            : _handle{std::exchange(other._handle, Traits::null())} {}

        auto operator=(UniqueHandle &&other) noexcept -> UniqueHandle & {
            if (this != &other) {
                reset();
                _handle = std::exchange(other._handle, Traits::null());
            }
            return *this;
        }

        UniqueHandle(const UniqueHandle &) = delete;
        auto operator=(const UniqueHandle &) -> UniqueHandle & = delete;

        ~UniqueHandle() { reset(); }

        [[nodiscard]] auto get() const -> handle_type { return _handle; }

    private:
        auto reset() -> void {
            if (_handle != Traits::null()) { Traits::free(_handle); }
            _handle = Traits::null();
        }

        handle_type _handle{Traits::null()};
    };

    struct GroupTraits {
        using handle_type = MPI_Group;
        static auto null() -> MPI_Group { return MPI_GROUP_NULL; }
        static auto free(MPI_Group &group) -> void { MPI_Group_free(&group); }
    };

    struct CommTraits {
        using handle_type = MPI_Comm;
        static auto null() -> MPI_Comm { return MPI_COMM_NULL; }
        static auto free(MPI_Comm &comm) -> void { MPI_Comm_free(&comm); }
    };

    using UniqueGroup = UniqueHandle<GroupTraits>;
    using UniqueComm = UniqueHandle<CommTraits>;
}// namespace reshuffle::mpi

#endif//RESHUFFLE_MPI_HANDLE_HPP
