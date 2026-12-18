#pragma once

#include "example_define.hpp"
#include "domain/octree/grid/ogrid_uniform.hpp"
#include "domain/octree/io/ognuplot_actor_wire_frame.hpp"

#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace octree_example {

using Grid2D = carpio::OGridUniform_<double, 2>;

inline std::unique_ptr<Grid2D> MakeGrid2D() {
    using Idx = Grid2D::Node::Idx;
    auto grid = std::make_unique<Grid2D>(Grid2D::Point(0.0, 0.0), 1.0, 3, 3);
    for (auto& root : *grid) root.new_full_children();
    grid->root_node(1, 0)->child[Idx::_PP_]->new_full_children();
    grid->root_node(2, 1)->child[Idx::_PM_]->new_full_children();
    grid->connect_neighbors();
    return grid;
}

inline void AddGridBackground2D(carpio::Gnuplot& gnu, const Grid2D& grid) {
    using namespace carpio;
    gnu.set_equal_aspect_ratio();
    gnu.set_xrange(-0.05, 3.05);
    gnu.set_yrange(-0.05, 3.05);
    gnu.cmd("unset key; unset border; set tics scale 0; set xtics 0.5; set ytics 0.5");
    auto edges = ToGnuplotActorWireFrame(grid);
    edges.style("with lines lw 1.4 lc rgb '#899BAA'");
    gnu.add(edges);
    for (const auto& root : grid) {
        auto outline = ToGnuplotActorWireFrame(root);
        outline.style("with lines lw 2.2 lc rgb '#283C54'");
        gnu.add(outline);
    }
}

inline void AddOwnerFill2D(carpio::Gnuplot& gnu, const Grid2D::Node& owner) {
    auto fill = carpio::ToGnuplotActorWireFrame(owner);
    fill.style("with filledcurves closed fc rgb '#DCEAF4' fs solid 1.0 noborder");
    gnu.add(fill);
}

inline void AddOwnerFaces2D(carpio::Gnuplot& gnu, const Grid2D& grid, Grid2D::const_pNode owner) {
    using namespace carpio;
    const auto center = owner->cell.center();
    constexpr double arrow_gap_ratio = 0.05;
    // Face order: -x, lower +x, upper +x, -y, +y.
    constexpr std::array colors{"#00856E", "#E05B13", "#0068C9", "#A33686", "#CF9410"};
    std::array<GnuplotActor, colors.size()> patches;
    GnuplotActor arrows;
    arrows.command("using 1:2:3:4 notitle ");
    arrows.style("with vectors head filled size 0.063,24,55 lw 2 lc rgb '#203C54'");
    GnuplotActor point;
    point.command("using 1:2 notitle ");
    point.style("with points pt 7 ps 0.8 lc rgb '#132B42'");
    point.data().push_back(ToString(center.x(), center.y(), " "));

    St count = 0;
    double perimeter = 0.0;
    for (const auto& face : grid.faces(owner)) {
        const auto p    = face.center();
        const auto half = 0.5 * face.area();
        const auto tangent = OrthogonalAxis2D(face.axis());
        auto start = p, end = p;
        start(tangent) -= half;  end(tangent)   += half; 
        
        auto& segment = patches.at(count);
        segment.command("using 1:2 notitle ");
        segment.style(std::string("with lines lw 3 lc rgb '") + colors[count] + "'");
        segment.data().push_back(ToString(start.x(), start.y(), " "));
        segment.data().push_back(ToString(end.x(),   end.y(), " "));
        // Keep the arrow aimed at the face center, including on split faces.
        const double dx = p.x() - center.x();
        const double dy = p.y() - center.y();
        const double gap = arrow_gap_ratio * owner->cell.get_d(face.axis());
        const double from = gap / std::hypot(dx, dy);
        const double to = 1.0 - gap / std::abs(p(face.axis()) - center(face.axis()));
        arrows.data().push_back(ToString(center.x() + from * dx, center.y() + from * dy, " ") + " " +
                                ToString((to - from) * dx, (to - from) * dy, " "));
        perimeter += face.area();
        ++count;
    }
    if (count != patches.size() || perimeter != 2 * (owner->cell.get_d(_X_) + owner->cell.get_d(_Y_))) {
        throw std::logic_error("Expected five faces covering the owner perimeter");
    }

    gnu.add(patches).add(arrows).add(point);
    std::cout << "2D owner: " << count << " faces, perimeter " << perimeter << '\n';
}

inline void Run2D() {
    constexpr double html_width_px = 590.0;
    constexpr double html_font_size_px = 16.0;
    constexpr double outer_margin = 0.01;
    constexpr double panel_gap = 0.01;
    constexpr auto aspect_ratio = FigureAspectRatio(1, outer_margin, panel_gap);
    const auto size = FigureSizeForHtml(html_width_px, aspect_ratio, 1.0, html_font_size_px);

    const auto grid = MakeGrid2D();
    const auto* owner = grid->root_node(1, 1)->child[Grid2D::Node::Idx::_PP_];

    std::filesystem::create_directories(FIG_PATH);
    const auto path = FIG_PATH + "octree_face_2d";
    carpio::Gnuplot gnu;
    // Gnuplot SVG uses pixel units for text, while FigureSizeForHtml returns points.
    gnu.set_terminal_svg(path, size.width_px, size.height_px, "Palatino",
                         size.font_size_pt * (96.0 / 72.0));
    const auto extent = 1.0 - 2.0 * outer_margin;
    gnu.cmd("set origin " + carpio::ToString(outer_margin, outer_margin, ","));
    gnu.cmd("set size " + carpio::ToString(extent, extent, ","));
    AddOwnerFill2D(gnu, *owner);
    AddGridBackground2D(gnu, *grid);
    AddOwnerFaces2D(gnu, *grid, owner);
    gnu.plot();
    gnu.cmd("unset output");
}

} // namespace octree_example
