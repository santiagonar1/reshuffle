#ifndef RESHUFFLE_GRID_OVERLAY_HPP
#define RESHUFFLE_GRID_OVERLAY_HPP

#include "block.hpp"
#include "block_overlay.hpp"
#include "coordinates.hpp"
#include "grid_layout.hpp"
#include "multidimensional_block.hpp"
#include "multidimensional_overlay.hpp"

#include <array>
#include <utility>
#include <vector>


namespace reshuffle::internal {
    template<std::size_t N>
    class GridOverlay {
    public:
        GridOverlay(const GridLayout<N> &origin, const GridLayout<N> &target);

        [[nodiscard]] auto get_coordinates_owners_origin_grid() const
                -> std::vector<Coordinates<N>>;
        [[nodiscard]] auto get_coordinates_owners_target_grid() const
                -> std::vector<Coordinates<N>>;
        [[nodiscard]] auto get_multidimensional_blocks_origin() const
                -> std::vector<MultidimensionalBlock<N>>;
        [[nodiscard]] auto get_multidimensional_blocks_target() const
                -> std::vector<MultidimensionalBlock<N>>;
        [[nodiscard]] auto get_num_overlays() const -> std::size_t;

        // Calls fn with every multidimensional overlay, in the order of the get_* functions above (the cartesian
        // product of the overlays in each dimension, last dimension fastest), without storing them
        template<typename F>
        auto for_each_overlay(F &&fn) const -> void;

    private:
        template<std::size_t DIM, typename F>
        auto for_each_overlay_impl(MultidimensionalOverlay<N> &current, F &fn) const -> void;

        template<typename R, typename Transform>
        [[nodiscard]] auto collect(Transform transform) const -> std::vector<R>;

        std::array<std::vector<BlockOverlay>, N> _blocks_overlay;
    };

    template<std::size_t N>
    GridOverlay<N>::GridOverlay(const GridLayout<N> &origin, const GridLayout<N> &target)
        : _blocks_overlay(get_blocks_overlay(origin.get_blocks(), target.get_blocks())) {}

    template<std::size_t N>
    auto GridOverlay<N>::get_num_overlays() const -> std::size_t {
        auto num_overlays = std::size_t{1};
        for (const auto &overlays: _blocks_overlay) { num_overlays *= overlays.size(); }
        return num_overlays;
    }

    template<std::size_t N>
    template<typename F>
    auto GridOverlay<N>::for_each_overlay(F &&fn) const -> void {
        auto current = MultidimensionalOverlay<N>{};
        for_each_overlay_impl<0>(current, fn);
    }

    template<std::size_t N>
    template<std::size_t DIM, typename F>
    auto GridOverlay<N>::for_each_overlay_impl(MultidimensionalOverlay<N> &current, F &fn) const
            -> void {
        for (const auto &overlay: _blocks_overlay[DIM]) {
            current[DIM] = overlay;
            if constexpr (DIM + 1 == N) {
                fn(std::as_const(current));
            } else {
                for_each_overlay_impl<DIM + 1>(current, fn);
            }
        }
    }

    template<std::size_t N>
    template<typename R, typename Transform>
    auto GridOverlay<N>::collect(Transform transform) const -> std::vector<R> {
        auto result = std::vector<R>{};
        result.reserve(get_num_overlays());
        for_each_overlay([&result, &transform](const MultidimensionalOverlay<N> &overlay) {
            result.emplace_back(transform(overlay));
        });
        return result;
    }

    template<std::size_t N>
    auto GridOverlay<N>::get_coordinates_owners_origin_grid() const -> std::vector<Coordinates<N>> {
        return collect<Coordinates<N>>(
                [](const auto &overlay) { return get_coordinates_origin(overlay); });
    }

    template<std::size_t N>
    auto GridOverlay<N>::get_coordinates_owners_target_grid() const -> std::vector<Coordinates<N>> {
        return collect<Coordinates<N>>(
                [](const auto &overlay) { return get_coordinates_target(overlay); });
    }

    template<std::size_t N>
    auto GridOverlay<N>::get_multidimensional_blocks_origin() const
            -> std::vector<MultidimensionalBlock<N>> {
        return collect<MultidimensionalBlock<N>>(
                [](const auto &overlay) { return get_multidimensional_block_origin(overlay); });
    }

    template<std::size_t N>
    auto GridOverlay<N>::get_multidimensional_blocks_target() const
            -> std::vector<MultidimensionalBlock<N>> {
        return collect<MultidimensionalBlock<N>>(
                [](const auto &overlay) { return get_multidimensional_block_target(overlay); });
    }
}// namespace reshuffle::internal

#endif//RESHUFFLE_GRID_OVERLAY_HPP
