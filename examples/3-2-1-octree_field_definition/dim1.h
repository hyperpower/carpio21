#pragma once

#include "example_define.hpp"
#include "domain/octree/grid/ogrid_uniform.hpp"
#include "domain/octree/io/ognuplot_actor_wire_frame.hpp"

#include <iostream>
#include <stdexcept>

namespace octree_example {

inline void Plot1D() {
    using namespace carpio;
    using Grid = OGridUniform_<double, 1>;
    static_assert(Grid::Node::NumChildren == 2);

    Grid grid(Grid::Point(0.0), 0.5, 2);
    auto* root = grid.root_node(1);
    root->new_full_children();
    root->child[1]->new_full_children();

    GnuplotActor centers;
    centers.command("using 1:2 notitle ");
    centers.style("with points pt 7 ps 1.5 lc rgb '#009E73'");
    double right = 0.0;
    St count = 0;
    for (const auto& leaf : grid.nodes(ONodeIteratorType::LEAF)) {
        const auto center = leaf.cell.center();
        if (leaf.cell.get(_M_, _X_) != right || grid.locate(center) != &leaf) {
            throw std::logic_error("Invalid binary subdivision");
        }
        right = leaf.cell.get(_P_, _X_);
        centers.data().push_back(ToString(center.x(), 0.0, " "));
        ++count;
    }
    if (right != 1.0 || count != 4) throw std::logic_error("Incomplete 1D grid");
    std::cout << "1D binary grid: " << count << " leaves\n";

    Gnuplot gnu;
    gnu.set_terminal_svg(FIG_PATH + "binary_grid", 800, 160, "Arial", 16, "background '#FFFFFF'");
    gnu.set_xrange(-0.06, 1.06);
    gnu.set_yrange(-0.1, 0.1);
    gnu.cmd("unset key; unset border; unset ytics");
    gnu.cmd("set xtics (0, 0.5, 0.75, 0.875, 1) scale 0");
    auto edges = ToGnuplotActorWireFrame(grid);
    edges.style("with linespoints lw 2 pt 2 ps 1.4 lc rgb '#283C54'");
    gnu.add(edges);
    gnu.add(centers);
    gnu.plot();
}

} // namespace octree_example
