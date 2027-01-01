#ifndef RESHUFFLE_LEFT_CLOSED_RANGE_HPP
#define RESHUFFLE_LEFT_CLOSED_RANGE_HPP

#include <algorithm>
#include <compare>
#include <iosfwd>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace reshuffle {
    namespace internal {
        // Out of line, so that the constructor stays small enough to be inlined
        [[noreturn]] auto throw_invalid_range() -> void;
    }// namespace internal

    class LeftClosedRange {
    public:
        class iterator {
        public:
            using iterator_category = std::forward_iterator_tag;
            using value_type = int;
            using difference_type = std::ptrdiff_t;
            using pointer = const int *;
            using reference = const int &;

            explicit iterator(const int value) : current(value) {}

            auto operator*() const -> reference { return current; }
            auto operator->() const -> pointer { return &current; }

            auto operator++() -> iterator & {
                ++current;
                return *this;
            }

            auto operator++(int) -> iterator {
                const iterator tmp = *this;
                ++current;
                return tmp;
            }

            auto operator==(const iterator &other) const -> bool {
                return current == other.current;
            }

        private:
            int current;
        };

        LeftClosedRange(int left_bound, int right_bound);
        LeftClosedRange();

        [[nodiscard]] auto begin() const -> iterator;
        [[nodiscard]] auto end() const -> iterator;


        [[nodiscard]] auto contains(int value) const -> bool;
        [[nodiscard]] auto get_left_bound() const -> int;
        [[nodiscard]] auto get_right_bound() const -> int;
        [[nodiscard]] auto get_length() const -> int;
        [[nodiscard]] auto get_overlay(const LeftClosedRange &other) const
                -> std::optional<LeftClosedRange>;
        [[nodiscard]] auto is_contiguous(const LeftClosedRange &other) const -> bool;
        [[nodiscard]] auto is_disjoint(const LeftClosedRange &other) const -> bool;
        [[nodiscard]] auto to_string() const -> std::string;

        auto operator==(const LeftClosedRange &other) const -> bool;
        [[nodiscard]] auto operator<=>(const LeftClosedRange &other) const -> std::strong_ordering;

    private:
        std::pair<int, int> _interval;
    };

    auto operator<<(std::ostream &os, const LeftClosedRange &range) -> std::ostream &;

    // The small members are defined here, in the header, so that they can be inlined: they are called for every block
    // in the hot paths of a shuffle
    inline LeftClosedRange::LeftClosedRange(const int left_bound, const int right_bound)
        : _interval{left_bound, right_bound} {
        if (left_bound > right_bound) [[unlikely]] { internal::throw_invalid_range(); }
    }

    inline LeftClosedRange::LeftClosedRange() : _interval{0, 0} {}

    inline auto LeftClosedRange::begin() const -> iterator { return iterator(_interval.first); }
    inline auto LeftClosedRange::end() const -> iterator { return iterator(_interval.second); }

    inline auto LeftClosedRange::contains(const int value) const -> bool {
        return _interval.first <= value and value < _interval.second;
    }

    inline auto LeftClosedRange::get_left_bound() const -> int { return _interval.first; }
    inline auto LeftClosedRange::get_right_bound() const -> int { return _interval.second; }
    inline auto LeftClosedRange::get_length() const -> int {
        return _interval.second - _interval.first;
    }

    inline auto LeftClosedRange::get_overlay(const LeftClosedRange &other) const
            -> std::optional<LeftClosedRange> {
        if (is_disjoint(other)) { return std::nullopt; }

        const auto left_bound = std::max(get_left_bound(), other.get_left_bound());
        const auto right_bound = std::min(get_right_bound(), other.get_right_bound());
        return LeftClosedRange{left_bound, right_bound};
    }

    inline auto LeftClosedRange::operator==(const LeftClosedRange &other) const -> bool {
        return _interval == other._interval;
    }

    inline auto LeftClosedRange::operator<=>(const LeftClosedRange &other) const
            -> std::strong_ordering {
        return _interval.second <=> other._interval.second;
    }

    inline auto LeftClosedRange::is_contiguous(const LeftClosedRange &other) const -> bool {
        return get_right_bound() == other.get_left_bound() or
               other.get_right_bound() == get_left_bound();
    }

    inline auto LeftClosedRange::is_disjoint(const LeftClosedRange &other) const -> bool {
        return other.get_left_bound() >= get_right_bound() or
               other.get_right_bound() <= get_left_bound();
    }

    namespace internal {
        // TODO: Maybe also implement are_overlapping
        [[nodiscard]] auto are_contiguous(const std::vector<LeftClosedRange> &intervals) -> bool;
    }// namespace internal
}// namespace reshuffle

#endif// RESHUFFLE_LEFT_CLOSED_RANGE_HPP
