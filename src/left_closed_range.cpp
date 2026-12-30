#include "reshuffle/left_closed_range.hpp"

#include "reshuffle/utils.hpp"

#include <algorithm>
#include <ostream>
#include <ranges>
#include <stdexcept>
#include <utility>

namespace reshuffle {
    namespace internal {
        auto throw_invalid_range() -> void {
            throw std::invalid_argument("The right bound cannot be smaller than the left bound");
        }
    }// namespace internal

    auto LeftClosedRange::to_string() const -> std::string {
        return "[" + std::to_string(get_left_bound()) + ", " + std::to_string(get_right_bound()) +
               ")";
    }

    auto operator<<(std::ostream &os, const LeftClosedRange &range) -> std::ostream & {
        return os << "[" << range.get_left_bound() << ", " << range.get_right_bound() << ")";
    }

    namespace internal {
        auto are_contiguous(const std::vector<LeftClosedRange> &intervals) -> bool {
            if (intervals.empty() or intervals.size() == 1) { return true; }

            const auto sorted_intervals = sort(intervals);
            auto pairs = std::views::zip(std::views::drop(sorted_intervals, 1), sorted_intervals);

            return std::ranges::all_of(pairs, [](const auto &pair) {
                const auto &[one, other] = pair;
                return one.is_contiguous(other);
            });
        }
    }// namespace internal

}// namespace reshuffle
