#ifndef CONCEPTS_HPP
#define CONCEPTS_HPP


#include <concepts>
#include <type_traits>
#include <zpp_bits.h>

#include "fixed_size.hpp"

namespace reshuffle::concepts {
    template<typename T>
    concept Aggregate = std::is_aggregate_v<T>;

    template<typename T>
    concept Serializable = Aggregate<T> || zpp::bits::concepts::has_serialize<T>;

    template<typename T>
    concept FundamentalType = std::is_fundamental_v<T>;

    template<typename T>
    concept MPIType = FundamentalType<T> || std::is_same_v<T, std::byte>;

    template<typename T>
    concept NeedsSerialization = !MPIType<T>;

    template<typename T>
    concept FixedSizeSerializable = internal::is_fixed_size_serializable_v<T>;

    template<typename T>
    concept Exchangeable = concepts::FundamentalType<T> or concepts::Serializable<T>;

    template<typename T>
    concept Int = std::same_as<std::remove_cvref_t<T>, int>;

    // How to manage one kind of MPI handle (e.g. MPI_Group) in mpi::UniqueHandle: the handle type, its null value
    // (e.g. MPI_GROUP_NULL), and how to free a handle (e.g. with MPI_Group_free). Handles are compared with the null
    // value, so they must be equality comparable. null() is a function rather than a constant because some MPI
    // implementations (e.g. Open MPI) define the null handles as addresses, which cannot be used at compile time
    template<typename T>
    concept MPIHandleTraits = std::equality_comparable<typename T::handle_type> and
                              requires(typename T::handle_type &handle) {
                                  { T::null() } -> std::same_as<typename T::handle_type>;
                                  { T::free(handle) } -> std::same_as<void>;
                              };
}// namespace reshuffle::concepts

#endif//CONCEPTS_HPP
