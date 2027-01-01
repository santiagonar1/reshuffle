#ifndef RESHUFFLE_DATA_DISTRIBUTION_HPP
#define RESHUFFLE_DATA_DISTRIBUTION_HPP

#include "grid_layout.hpp"
#include "processor_grid.hpp"

#include <memory>

namespace reshuffle::distribution {

    template<std::size_t N>
    class DataDistribution {
    public:
        virtual ~DataDistribution() = default;

        [[nodiscard]] virtual auto get_grid_layout() const -> const GridLayout<N> & = 0;
        [[nodiscard]] virtual auto get_processor_grid() const -> const ProcessorGrid<N> & = 0;
        [[nodiscard]] virtual auto is_block_wise() const -> bool = 0;
        [[nodiscard]] virtual auto clone() const -> std::unique_ptr<DataDistribution> = 0;

        // Equal if they have the same processor grid and the same grid layout
        [[nodiscard]] auto operator==(const DataDistribution &other) const -> bool;

    protected:
        // True if other is of the same type and was built from the same parameters, so that both have the same grid
        // layout: then operator== does not need to compare the layouts, which is linear in their number of blocks.
        // False only means that it cannot tell: different parameters can still give the same layout. A distribution
        // without parameters that determine its layout can always return false
        [[nodiscard]] virtual auto has_same_parameters(const DataDistribution &other) const
                -> bool = 0;
    };

    template<std::size_t N>
    auto DataDistribution<N>::operator==(const DataDistribution &other) const -> bool {
        if (not(get_processor_grid() == other.get_processor_grid())) { return false; }
        if (has_same_parameters(other)) { return true; }
        return get_grid_layout() == other.get_grid_layout();
    }

}// namespace reshuffle::distribution

#endif//RESHUFFLE_DATA_DISTRIBUTION_HPP
