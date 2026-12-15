#pragma once

#include "domain/octree/grid/ogrid_uniform.hpp"

#include <iterator>

namespace octree_example {

inline void Run3D() {
    using Grid = carpio::OGridUniform_<double, 3>;
    static_assert(std::input_iterator<Grid::face_iterator>);
    // TODO: Add the 3D face example.
}

} // namespace octree_example
