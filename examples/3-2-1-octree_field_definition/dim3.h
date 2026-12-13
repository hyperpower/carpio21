#pragma once

#include "example_define.hpp"
#include "domain/octree/grid/ogrid_uniform.hpp"
#include "io/plotly.hpp"

#include <iostream>
#include <vector>

namespace octree_example {

inline void Plot3D() {
    using namespace carpio;
    using Grid = OGridUniform_<double, 3>;
    Grid grid(Grid::Point(0.0, 0.0, 0.0), 0.5, 2, 2, 2);
    auto* root = grid.root_node(1, 1, 1);
    root->new_full_children();
    root->child[7]->new_full_children();

    std::vector<Grid::Point> edges, centers;
    for (const auto& leaf : grid.nodes(ONodeIteratorType::LEAF)) {
        centers.push_back(leaf.cell.center());
        const auto low = leaf.cell.origin();
        const auto high = leaf.cell.get_maxium();
        // Each bit selects the low or high coordinate along one axis.
        for (St i = 0; i < 8; ++i) {
            const Grid::Point corner(i & 1 ? high.x() : low.x(),
                                     i & 2 ? high.y() : low.y(),
                                     i & 4 ? high.z() : low.z());
            for (St axis = 0; axis < 3; ++axis) {
                if (i & (St{1} << axis)) continue;
                auto end = corner;
                end[axis] = high[axis];
                edges.push_back(corner);
                edges.push_back(end);
            }
        }
    }
    std::cout << "3D octree grid: " << centers.size() << " leaves\n";

    Plotly plot;
    plot.margin(0, 0, 0, 0);
    plot.layout("height", 530.0);
    plot.layout("scene_aspectmode", "cube");
    plot.layout("scene_camera_eye_x", 1.5);
    plot.layout("scene_camera_eye_y", -1.6);
    plot.layout("scene_camera_eye_z", 1.15);
    plot.layout("legend_orientation", "h");

    PlotlyActor frame("Scatter3d");
    frame.data_xyz(edges, 2);
    frame.update("mode", "lines");
    frame.update("name", "Leaf edges");
    frame.update("line_color", "#283C54");
    frame.update("line_width", 2);
    frame.update("hoverinfo", "skip");
    plot.add(frame);

    PlotlyActor points("Scatter3d");
    points.data_xyz(centers);
    points.update("mode", "markers");
    points.update("name", "Cell centers");
    points.update("marker_color", "#009E73");
    points.update("marker_size", 4);
    plot.add(points);
    plot.write(FIG_PATH + "octree_grid", "div");
    plot.write(FIG_PATH + "octree_grid", "html");
}

} // namespace octree_example
