#ifndef RESHUFFLE_BLOCK_HPP
#define RESHUFFLE_BLOCK_HPP

#include <compare>
#include <map>
#include <span>
#include <utility>
#include <vector>

#include "interval.hpp"
#include "profiler.hpp"
#include "rank_id.hpp"

namespace reshuffle {
    class Block {
    public:
        Block();
        Block(Interval interval, RankId owner);

        [[nodiscard]] auto get_interval() const -> const Interval &;
        [[nodiscard]] auto get_owner() const -> RankId;
        [[nodiscard]] auto get_num_elements() const -> int;

        [[nodiscard]] auto operator==(const Block &other) const -> bool;
        [[nodiscard]] auto operator<=>(const Block &other) const -> std::strong_ordering;


    private:
        Interval _interval;
        RankId _owner;
    };

    auto operator<<(std::ostream &os, const Block &block) -> std::ostream &;

    // The small members are defined here, in the header, so that they can be inlined: they are called for every block
    // in the hot paths of a shuffle
    inline Block::Block() : _interval{0, 0}, _owner{-1} {}

    inline Block::Block(const Interval interval, const RankId owner)
        : _interval{interval}, _owner{owner} {}

    inline auto Block::get_interval() const -> const Interval & { return _interval; }

    inline auto Block::get_owner() const -> RankId { return _owner; }

    inline auto Block::get_num_elements() const -> int { return _interval.get_length(); }

    inline auto Block::operator==(const Block &other) const -> bool {
        return _interval == other._interval && _owner == other._owner;
    }

    inline auto Block::operator<=>(const Block &other) const -> std::strong_ordering {
        return _interval <=> other._interval;
    }

    // Takes a group of disjoint blocks and transform them in a series of
    // contiguous blocks
    auto make_contiguous(const std::vector<Block> &blocks) -> std::vector<Block>;

    auto get_num_elements_per_processor(const std::vector<Block> &blocks) -> std::map<RankId, int>;

    auto group_by_processor(const std::vector<Block> &blocks) -> std::vector<Block>;

    template<typename T>
    auto extract_data(std::span<const T> data, const Block &block) -> std::span<const T> {
        PROFILE_SCOPE_NAMED("Block::extract_data");
        const auto start = block.get_interval().get_left_bound();
        const auto finish = start + block.get_interval().get_length();

        if (start < 0 or std::cmp_greater_equal(start, data.size()) or
            std::cmp_greater(finish, data.size())) {
            throw std::out_of_range("[extract_data] Block is out of bounds");
        }

        return {data.begin() + start, data.begin() + finish};
    }
}// namespace reshuffle


#endif//RESHUFFLE_BLOCK_HPP
