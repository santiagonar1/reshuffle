#ifndef SERIALIZE_HPP
#define SERIALIZE_HPP

#include "concepts.hpp"
#include "profiler.hpp"

#include <algorithm>
#include <cstddef>
#include <format>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace reshuffle::internal {

    // The number of bytes one value of a FixedSizeSerializable type takes once serialized. Computed once per type,
    // by serializing a default-constructed value
    template<concepts::FixedSizeSerializable T>
        requires concepts::Serializable<T>
    [[nodiscard]] auto get_serialized_size() -> std::size_t {
        static const auto size = [] {
            auto bytes = std::vector<std::byte>{};
            auto out = zpp::bits::out{bytes};
            out(T{}).or_throw();
            return bytes.size();
        }();
        return size;
    }

    // We define it this way to make sure we never call this with something that does not
    // require serialization (e.g., an integer), as this operation has an overhead
    template<concepts::NeedsSerialization T>
        requires concepts::Serializable<T>
    [[nodiscard]] auto serialize(std::span<const T> values) -> std::vector<std::byte> {
        PROFILE_SCOPE_NAMED("serialize");

        auto bytes = std::vector<std::byte>{};
        // By default, zpp::bits shrinks the buffer to the bytes written after every call (nested ones included), so
        // that the next value always has to enlarge it again, and std::vector::resize zero-fills the new part. With a
        // growing buffer this makes serialization quadratic in the number of values. no_fit_size keeps the spare
        // capacity, so that the buffer grows geometrically, and we shrink it once at the end
        auto out = zpp::bits::out{bytes, zpp::bits::no_fit_size{}};
        // If every value takes the same number of bytes, we know the final size: allocate it once
        if constexpr (concepts::FixedSizeSerializable<T>) {
            bytes.resize(values.size() * get_serialized_size<T>());
        }

        std::ranges::for_each(values, [&out](const auto &p) { out(p).or_throw(); });

        bytes.resize(out.position());
        return bytes;
    }

    // We define it this way to make sure we never call this with something that does not
    // require serialization (e.g., an integer), as this operation has an overhead
    template<concepts::NeedsSerialization T>
        requires concepts::Serializable<T>
    [[nodiscard]] auto serialize(const std::vector<T> &values) -> std::vector<std::byte> {
        return serialize(std::span{values});
    }

    // We define it this way to make sure we never call this with something that does not
    // require serialization (e.g., an integer), as this operation has an overhead
    template<concepts::NeedsSerialization T>
        requires concepts::Serializable<T>
    [[nodiscard]] auto serialize(std::span<T> values) -> std::vector<std::byte> {
        return serialize(std::span<const T>(values));
    }

    template<concepts::NeedsSerialization T>
        requires concepts::Serializable<T>
    auto serialize(std::span<const T> values, std::span<std::byte> save_here) -> void {
        PROFILE_SCOPE_NAMED("serialize");

        auto out = zpp::bits::out{save_here};
        std::ranges::for_each(values, [&out](const auto &p) { out(p).or_throw(); });
    }

    template<concepts::NeedsSerialization T>
        requires concepts::Serializable<T>
    auto serialize(const std::vector<T> &values, std::span<std::byte> save_here) -> void {
        serialize(std::span{values}, save_here);
    }

    template<concepts::NeedsSerialization T>
        requires concepts::Serializable<T>
    auto serialize(std::span<T> values, std::span<std::byte> save_here) -> void {
        serialize(std::span<const T>{values}, save_here);
    }

    // We define it this way to make sure we never call this with something that does not
    // require serialization (e.g., an integer), as this operation has an overhead
    template<concepts::NeedsSerialization T>
        requires concepts::Serializable<T>
    [[nodiscard]] auto deserialize(std::span<const std::byte> bytes) -> std::vector<T> {
        PROFILE_SCOPE_NAMED("deserialize");

        auto in = zpp::bits::in(bytes);

        // If every value takes the same number of bytes, we know how many values there are: they are read straight
        // into their place, without constructing, moving and appending each one
        if constexpr (concepts::FixedSizeSerializable<T>) {
            const auto serialized_size = get_serialized_size<T>();
            // A size of 0 would make the number of values undefined (a type marked as fixed size by mistake)
            if (serialized_size == 0 or bytes.size() % serialized_size != 0) {
                throw std::invalid_argument(std::format(
                        "The number of bytes ({}) is not a multiple of the size of a value ({})",
                        bytes.size(), serialized_size));
            }
            auto values = std::vector<T>(bytes.size() / serialized_size);
            for (auto &value: values) { in(value).or_throw(); }
            return values;
        } else {
            auto values = std::vector<T>();
            while (in.position() < bytes.size()) {
                T p;
                in(p).or_throw();
                values.push_back(std::move(p));
            }
            return values;
        }
    }

    // We define it this way to make sure we never call this with something that does not
    // require serialization (e.g., an integer), as this operation has an overhead
    template<concepts::NeedsSerialization T>
        requires concepts::Serializable<T>
    [[nodiscard]] auto deserialize(const std::vector<std::byte> &bytes) -> std::vector<T> {
        return deserialize<T>(std::span{bytes});
    }
}// namespace reshuffle::internal

#endif//SERIALIZE_HPP
