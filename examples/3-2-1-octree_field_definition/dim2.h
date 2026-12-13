#pragma once

#include "example_define.hpp"
#include "domain/octree/grid/ogrid_uniform.hpp"
#include "domain/octree/io/ognuplot_actor_wire_frame.hpp"

#include <iostream>

namespace octree_example {

inline void Plot2D() {
    using namespace carpio;
    using Grid = OGridUniform_<double, 2>;
    Grid grid(Grid::Point(0.0, 0.0), 0.5, 2, 2);
    auto* root = grid.root_node(1, 1);
    root->new_full_children();
    root->child[3]->new_full_children();

    GnuplotActor centers;
    centers.command("using 1:2 notitle ");
    centers.style("with points pt 7 ps 1.5 lc rgb '#009E73'");
    for (const auto& leaf : grid.nodes(ONodeIteratorType::LEAF)) {
        const auto p = leaf.cell.center();
        centers.data().push_back(ToString(p.x(), p.y(), " "));
    }
    std::cout << "2D quadtree grid: " << centers.data().size() << " leaves\n";

    Gnuplot gnu;
    gnu.set_terminal_svg(FIG_PATH + "quadtree_grid", 620, 590, "Arial", 16, "background '#FFFFFF'");
    gnu.set_equal_aspect_ratio();
    gnu.set_xrange(-0.03, 1.03);
    gnu.set_yrange(-0.03, 1.03);
    gnu.cmd("unset key; unset border; set tics scale 0; set xtics 0.25; set ytics 0.25");
    auto edges = ToGnuplotActorWireFrame(grid);
    edges.style("with lines lw 2 lc rgb '#283C54'");
    gnu.add(edges);
    gnu.add(centers);
    gnu.plot();
}

} // namespace octree_example
